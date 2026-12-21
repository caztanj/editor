#!/bin/sh
set -eu

editor_version="1"
version_define="-DEDITOR_VERSION=\"$editor_version\""

mode="debug"
enable_raylib=0
build_static=0
build_shared=0

for argument in "$@"; do
    case "$argument" in
        debug|release)
            mode="$argument"
            ;;
        --raylib)
            enable_raylib=1
            ;;
        --static)
            build_static=1
            ;;
        --shared)
            build_shared=1
            ;;
        *)
            printf "Usage: %s [debug|release] [--raylib] [--static] [--shared]\n" "$0" >&2
            exit 1
            ;;
    esac
done

case "$mode" in
    debug)
        output_directory="build_debug"
        optimization_flags="-g -O0"
        raylib_optimization_flags="-g -O0"
        ;;
    release)
        output_directory="build_release"
        optimization_flags="-O2 -DNDEBUG"
        raylib_optimization_flags="-O2"
        ;;
esac

mkdir -p "$output_directory"

operating_system="$(uname -s)"

if [ "$build_static" -eq 1 ] || [ "$build_shared" -eq 1 ]; then
    library_object_path="$output_directory/libeditor.o"
    # shellcheck disable=SC2086
    cc -c src/lib.c -o "$library_object_path" $optimization_flags -fPIC -fvisibility=hidden -DEDITOR_BUILDING_LIBRARY -DEDITOR_SHARED "$version_define" -I./include -Wall -Wextra -pedantic -std=c11 -pthread

    if [ "$build_static" -eq 1 ]; then
        localized_object_path="$output_directory/libeditor_localized.o"
        static_archive_path="$output_directory/libeditor.a"

        if [ "$operating_system" = "Darwin" ]; then
            ld -r -exported_symbol '_editor_*' "$library_object_path" -o "$localized_object_path"
        elif command -v objcopy >/dev/null 2>&1; then
            objcopy --localize-hidden "$library_object_path" "$localized_object_path"
        else
            cp "$library_object_path" "$localized_object_path"
        fi

        rm -f "$static_archive_path"
        ar rcs "$static_archive_path" "$localized_object_path"
        rm -f "$localized_object_path"
    fi

    if [ "$build_shared" -eq 1 ]; then
        if [ "$operating_system" = "Darwin" ]; then
            # shellcheck disable=SC2086
            cc "$library_object_path" -o "$output_directory/libeditor.dylib" $optimization_flags -dynamiclib -install_name @rpath/libeditor.dylib -pthread
        else
            # shellcheck disable=SC2086
            cc "$library_object_path" -o "$output_directory/libeditor.so" $optimization_flags -shared -Wl,-soname,libeditor.so.1 -pthread
            ln -sf "libeditor.so" "$output_directory/libeditor.so.1"
        fi
    fi

    rm -f "$library_object_path"

    if [ "$enable_raylib" -eq 0 ]; then
        exit 0
    fi
fi

if [ "$enable_raylib" -eq 0 ]; then
    # shellcheck disable=SC2086
    cc src/main.c -o "$output_directory/editor" $optimization_flags "$version_define" -Wall -Wextra -pedantic -std=c11 -pthread
    exit 0
fi

raylib_source_directory="${RAYLIB_SOURCE_DIRECTORY:-}"
if [ -n "$raylib_source_directory" ]; then
    if [ ! -f "$raylib_source_directory/raylib.h" ] || [ ! -f "$raylib_source_directory/rcore.c" ]; then
        printf "Error: RAYLIB_SOURCE_DIRECTORY does not contain raylib sources: %s\n" "$raylib_source_directory" >&2
        exit 1
    fi
else
    for candidate_directory in ./raylib*/src ./vendor/raylib/src; do
        if [ -d "$candidate_directory" ] && [ -f "$candidate_directory/raylib.h" ] && [ -f "$candidate_directory/rcore.c" ]; then
            raylib_source_directory="$candidate_directory"
            break
        fi
    done
fi

if [ -z "$raylib_source_directory" ]; then
    printf "Error: vendored raylib source directory not found (expected ./raylib*/src or ./vendor/raylib/src)\n" >&2
    exit 1
fi

raylib_build_directory="$output_directory/raylib"
raylib_archive_path="$raylib_build_directory/libraylib.a"
mkdir -p "$raylib_build_directory"

raylib_compiler_flags="-std=c99 -Wall -Wno-missing-braces -Werror=pointer-arith -Werror=implicit-function-declaration -fno-strict-aliasing -DPLATFORM_DESKTOP_GLFW -DGRAPHICS_API_OPENGL_33 -DSUPPORT_MODULE_RMODELS=0 -DSUPPORT_MODULE_RAUDIO=0"
rglfw_extra_flags=""
editor_link_flags=""
wayland_protocol_directory=""
macos_helper_object_path=""

generate_wayland_protocol_headers() {
    protocol_xml="$1"
    protocol_basename="$2"
    header_path="$wayland_protocol_directory/$protocol_basename.h"
    code_path="$wayland_protocol_directory/$protocol_basename-code.h"

    if [ ! -f "$protocol_xml" ]; then
        printf "Error: missing Wayland protocol XML: %s\n" "$protocol_xml" >&2
        exit 1
    fi

    if [ ! -f "$header_path" ] || [ "$protocol_xml" -nt "$header_path" ]; then
        wayland-scanner client-header "$protocol_xml" "$header_path"
    fi

    if [ ! -f "$code_path" ] || [ "$protocol_xml" -nt "$code_path" ]; then
        wayland-scanner private-code "$protocol_xml" "$code_path"
    fi
}

case "$operating_system" in
    Linux)
        raylib_compiler_flags="$raylib_compiler_flags -D_DEFAULT_SOURCE -fPIC"
        rglfw_extra_flags="-U_GNU_SOURCE"
        linux_backend_count=0

        if [ -f /usr/include/X11/Xlib.h ]; then
            raylib_compiler_flags="$raylib_compiler_flags -D_GLFW_X11"
            linux_backend_count=$((linux_backend_count + 1))
        fi

        if command -v wayland-scanner >/dev/null 2>&1 && [ -f /usr/include/wayland-client-core.h ] && [ -f /usr/include/xkbcommon/xkbcommon.h ]; then
            raylib_compiler_flags="$raylib_compiler_flags -D_GLFW_WAYLAND"
            wayland_protocol_directory="$raylib_build_directory/wayland"
            wayland_source_directory="$raylib_source_directory/external/glfw/deps/wayland"
            mkdir -p "$wayland_protocol_directory"

            generate_wayland_protocol_headers "$wayland_source_directory/wayland.xml" "wayland-client-protocol"
            generate_wayland_protocol_headers "$wayland_source_directory/xdg-shell.xml" "xdg-shell-client-protocol"
            generate_wayland_protocol_headers "$wayland_source_directory/xdg-decoration-unstable-v1.xml" "xdg-decoration-unstable-v1-client-protocol"
            generate_wayland_protocol_headers "$wayland_source_directory/viewporter.xml" "viewporter-client-protocol"
            generate_wayland_protocol_headers "$wayland_source_directory/relative-pointer-unstable-v1.xml" "relative-pointer-unstable-v1-client-protocol"
            generate_wayland_protocol_headers "$wayland_source_directory/pointer-constraints-unstable-v1.xml" "pointer-constraints-unstable-v1-client-protocol"
            generate_wayland_protocol_headers "$wayland_source_directory/fractional-scale-v1.xml" "fractional-scale-v1-client-protocol"
            generate_wayland_protocol_headers "$wayland_source_directory/xdg-activation-v1.xml" "xdg-activation-v1-client-protocol"
            generate_wayland_protocol_headers "$wayland_source_directory/idle-inhibit-unstable-v1.xml" "idle-inhibit-unstable-v1-client-protocol"

            linux_backend_count=$((linux_backend_count + 1))
        fi

        if [ "$linux_backend_count" -eq 0 ]; then
            printf "Error: neither X11 nor Wayland development headers were found for raylib\n" >&2
            exit 1
        fi

        editor_link_flags="-lm -ldl -lpthread -lrt -lGL"

        if [ -f /usr/include/X11/Xlib.h ]; then
            editor_link_flags="$editor_link_flags -lX11"
        fi
        ;;
    Darwin)
        rglfw_extra_flags="-x objective-c"
        editor_link_flags="-framework CoreVideo -framework IOKit -framework Cocoa -framework OpenGL -framework QuartzCore -lm"
        ;;
    OpenBSD|FreeBSD|NetBSD|DragonFly)
        for include_directory in /usr/local/include /usr/pkg/include /usr/X11R6/include /usr/X11R7/include; do
            if [ -d "$include_directory" ]; then
                raylib_compiler_flags="$raylib_compiler_flags -I$include_directory"
            fi
        done

        for library_directory in /usr/local/lib /usr/X11R6/lib /usr/X11R7/lib; do
            if [ -d "$library_directory" ]; then
                editor_link_flags="$editor_link_flags -L$library_directory"
            fi
        done

        editor_link_flags="$editor_link_flags -lm -lpthread -lGL -lX11"
        ;;
    *)
        printf "Error: unsupported operating system for raylib build: %s\n" "$operating_system" >&2
        exit 1
        ;;
esac

flags_stamp_path="$raylib_build_directory/flags.stamp"
current_flags_stamp="$raylib_source_directory|$raylib_optimization_flags|$raylib_compiler_flags|$rglfw_extra_flags"
force_rebuild=0

if [ ! -f "$flags_stamp_path" ] || [ "$(cat "$flags_stamp_path")" != "$current_flags_stamp" ]; then
    force_rebuild=1
fi

needs_archive=0

compile_raylib_module() {
    module_name="$1"
    module_extra_flags="$2"
    source_path="$raylib_source_directory/$module_name.c"
    object_path="$raylib_build_directory/$module_name.o"
    needs_compile=0

    if [ "$force_rebuild" -eq 1 ] || [ ! -f "$object_path" ]; then
        needs_compile=1
    elif [ "$source_path" -nt "$object_path" ] ||
         [ "$raylib_source_directory/raylib.h" -nt "$object_path" ] ||
         [ "$raylib_source_directory/config.h" -nt "$object_path" ] ||
         [ "$raylib_source_directory/rlgl.h" -nt "$object_path" ]; then
        needs_compile=1
    elif [ "$module_name" = "rcore" ] && [ "$raylib_source_directory/platforms/rcore_desktop_glfw.c" -nt "$object_path" ]; then
        needs_compile=1
    fi

    if [ "$needs_compile" -eq 1 ]; then
        if [ -n "$wayland_protocol_directory" ] && [ "$module_name" = "rglfw" ]; then
            # shellcheck disable=SC2086
            cc $raylib_optimization_flags $raylib_compiler_flags -I"$raylib_source_directory" -I"$raylib_source_directory/external/glfw/include" -I"$wayland_protocol_directory" $module_extra_flags -c "$source_path" -o "$object_path"
        else
            # shellcheck disable=SC2086
            cc $raylib_optimization_flags $raylib_compiler_flags -I"$raylib_source_directory" -I"$raylib_source_directory/external/glfw/include" $module_extra_flags -c "$source_path" -o "$object_path"
        fi

        needs_archive=1
    fi
}

compile_raylib_module "rcore" ""
compile_raylib_module "rshapes" ""
compile_raylib_module "rtextures" ""
compile_raylib_module "rtext" ""
compile_raylib_module "rglfw" "$rglfw_extra_flags"

if [ "$operating_system" = "Darwin" ]; then
    macos_helper_source_path="src/renderers/raylib_macos.m"
    macos_helper_object_path="$raylib_build_directory/raylib_macos.o"

    if [ "$force_rebuild" -eq 1 ] || [ ! -f "$macos_helper_object_path" ] || [ "$macos_helper_source_path" -nt "$macos_helper_object_path" ]; then
        # shellcheck disable=SC2086
        cc $optimization_flags -Wall -Wextra -x objective-c -c "$macos_helper_source_path" -o "$macos_helper_object_path"
    fi
fi

if [ "$needs_archive" -eq 1 ] || [ ! -f "$raylib_archive_path" ]; then
    rm -f "$raylib_archive_path"
    ar rcs "$raylib_archive_path" \
        "$raylib_build_directory/rcore.o" \
        "$raylib_build_directory/rshapes.o" \
        "$raylib_build_directory/rtextures.o" \
        "$raylib_build_directory/rtext.o" \
        "$raylib_build_directory/rglfw.o"
fi

if [ "$force_rebuild" -eq 1 ]; then
    printf "%s" "$current_flags_stamp" > "$flags_stamp_path"
fi

if [ -n "$macos_helper_object_path" ]; then
    # shellcheck disable=SC2086
    cc src/main.c "$macos_helper_object_path" -o "$output_directory/editor" $optimization_flags "$version_define" -Wall -Wextra -pedantic -std=c11 -pthread -DEDITOR_ENABLE_RAYLIB -I"$raylib_source_directory" "$raylib_archive_path" $editor_link_flags
else
    # shellcheck disable=SC2086
    cc src/main.c -o "$output_directory/editor" $optimization_flags "$version_define" -Wall -Wextra -pedantic -std=c11 -pthread -DEDITOR_ENABLE_RAYLIB -I"$raylib_source_directory" "$raylib_archive_path" $editor_link_flags
fi

# editor

Text editor in C11 with a terminal renderer and an optional Raylib renderer.

## Build

Requires a C11 compiler (`cc`) and POSIX threads (`-pthread`).

```sh
./first.sh debug
./first.sh release
./first.sh debug --raylib
./first.sh release --raylib
./first.sh debug --static
./first.sh release --static
./first.sh debug --shared
./first.sh release --shared
./first.sh release --static --shared
```

Output binaries are placed in `build_debug/editor` and `build_release/editor`.

With `--static` or `--shared`, the headless library is written to `build_debug/` or `build_release/` as `libeditor.a` and `libeditor.so` (`libeditor.dylib` on macOS). The public C11 header is `include/editor.h`. Link consumers with `-pthread`.

### Jai Bindings

Jai bindings live in `bindings/jai/` and load staged library binaries from `bindings/jai/linux/` or `bindings/jai/macos/` (gitignored).

Build `libeditor`, stage the binaries, and regenerate `bindings/jai/bindings.jai`:

```sh
jai-linux bindings/jai/generate.jai - -compile
```

Pass `-debug` to stage debug binaries from `build_debug/` instead of `build_release/`.

Import the module from Jai with:

```jai
#import,dir "bindings/jai";                    // Static linking (default)
#import,dir "bindings/jai"(LINK_STATIC = false); // Shared library linking
```

Run the smoke test:

```sh
jai-linux bindings/jai/examples/smoke_test.jai -output_path /tmp -exe editor_jai_smoke_test
/tmp/editor_jai_smoke_test
```

Additional requirements for `--raylib` (built from `vendor/raylib/`):

- Linux: OpenGL and X11 and/or Wayland (`wayland-scanner`, `wayland-client`, `xkbcommon`) development headers.
- macOS: `CoreVideo`, `IOKit`, `Cocoa`, `OpenGL`, and `QuartzCore` frameworks.
- BSD: OpenGL and X11 headers and libraries.

## Usage

```sh
editor [options] [--] [file[:line[:column]] | directory ...]
```

- `-h`, `--help`: print usage and exit
- `-v`, `--version`: print version and exit
- `--terminal`: use the terminal renderer
- `--raylib`: use the Raylib renderer (falls back to terminal on failure)
- `--detached`: detach from the terminal (only valid with `--raylib`; fails without falling back to terminal)
- `--`: treat remaining arguments as paths

See the manual page for keybindings, settings keys, and dialog controls:

```sh
man ./man/man1/editor.1
```

## Files

- Config and `[keybindings]`: `$XDG_CONFIG_HOME/editor/settings` (`~/.config/editor/settings` on Linux, `~/Library/Application Support/editor/settings` on macOS)
- Sessions: `$XDG_CACHE_HOME/editor/sessions/` (`~/.cache/editor/sessions/` on Linux, `~/Library/Caches/editor/sessions/` on macOS)

## Layout

```text
first.sh
bindings/
  jai/
include/editor.h
man/man1/editor.1
vendor/raylib/
src/
  main.c
  core.c
  lib.c
  editor/
  platform/
  renderers/
  syntax/
  themes/
```

## License

`editor` is licensed under the ISC License (see `LICENSE`).

`vendor/raylib/` contains a modified copy of Raylib 6.2 under the zlib/libpng license (see `vendor/raylib/LICENSE`), with local modifications in `src/rcore.c` and `src/platforms/rcore_desktop_glfw.c`.

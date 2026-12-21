#run,stallable {
    set_build_options_dc(.{do_output = false});

    root_options := get_build_options();
    arguments    := root_options.compile_time_command_line;

    if !generate_editor_bindings(arguments) {
        compiler_set_workspace_status(.FAILED);
    }
}

generate_editor_bindings :: (arguments: [] string) -> bool {
    using BG;

    previous_working_directory := copy_string(get_working_directory());
    defer {
        set_working_directory(previous_working_directory);
        free(previous_working_directory);
    }

    generator_directory := #filepath;
    set_working_directory(generator_directory);

    compile_library := array_find(arguments, "-compile");
    compile_debug   := array_find(arguments, "-debug");

    library_directory: string;
    if OS == {
        case .LINUX;
            library_directory = "linux";
        case .MACOS;
            library_directory = "macos";
        case;
            log_error("Unsupported operating system for editor Jai bindings: %\n", OS);
            return false;
    }

    build_mode       := ifx compile_debug then "debug" else "release";
    source_directory := ifx compile_debug then "../../build_debug" else "../../build_release";

    if compile_library {
        result := run_command("sh", "first.sh", build_mode, "--static", "--shared", working_directory = "../..", capture_and_return_output = true, print_captured_output = true);
        if result.exit_code != 0 {
            log_error("Failed to build libeditor via first.sh (exit code %).\n", result.exit_code);
            return false;
        }
    }

    if !stage_library_binaries(source_directory, library_directory) {
        return false;
    }

    options: Generate_Bindings_Options;
    {
        using options;

        array_add(*library_search_paths, library_directory);
        array_add(*libraries,            .{filename = "libeditor"});
        array_add(*include_paths,        "../../include");
        array_add(*source_files,         "../../include/editor.h");

        generate_library_declarations       = false;
        add_generator_command               = false;
        header                              = "// Auto-generated from include/editor.h by bindings/jai/generate.jai.\n";
        auto_detect_enum_prefixes           = true;
        strip_enum_prefixes                 = true;
        alias_original_enum_names           = false;
        generate_compile_time_struct_checks = true;
        log_stripped_declarations           = false;
    }

    return generate_bindings(options, "bindings.jai");
}

stage_library_binaries :: (source_directory: string, library_directory: string) -> bool {
    shared_directory := tprint("%/shared", library_directory);

    if !make_directory_if_it_does_not_exist(shared_directory, recursive = true) {
        log_error("Could not create library directory '%'.\n", shared_directory);
        return false;
    }

    #if OS == .LINUX {
        copy_if_exists(tprint("%/libeditor.a",  source_directory), tprint("%/libeditor.a",  library_directory));
        copy_if_exists(tprint("%/libeditor.so", source_directory), tprint("%/libeditor.so", shared_directory));

        if file_exists(tprint("%/libeditor.so", shared_directory)) {
            if !create_symlink("libeditor.so",        tprint("%/libeditor.so.1", shared_directory))  return false;
            if !create_symlink("shared/libeditor.so", tprint("%/libeditor.so",   library_directory)) return false;
            if !create_symlink("shared/libeditor.so", tprint("%/libeditor.so.1", library_directory)) return false;
        }
    } else #if OS == .MACOS {
        copy_if_exists(tprint("%/libeditor.a",     source_directory), tprint("%/libeditor.a",     library_directory));
        copy_if_exists(tprint("%/libeditor.dylib", source_directory), tprint("%/libeditor.dylib", shared_directory));

        if file_exists(tprint("%/libeditor.dylib", shared_directory)) {
            if !create_symlink("shared/libeditor.dylib", tprint("%/libeditor.dylib", library_directory)) return false;
        }
    }

    static_library_path := tprint("%/libeditor.a", library_directory);
    if !file_exists(static_library_path) {
        log_error("Missing '%'. Run with '- -compile' or run './first.sh release --static --shared' first.\n", static_library_path);
        return false;
    }

    return true;
}

create_symlink :: (target: string, link_path: string) -> bool {
    result := run_command("ln", "-sf", target, link_path);
    if result.exit_code != 0 {
        log_error("Failed to create symlink '%' -> '%'.\n", link_path, target);
        return false;
    }

    return true;
}

copy_if_exists :: (source_path: string, destination_path: string) {
    if !file_exists(source_path) return;
    if !copy_file(source_path, destination_path) {
        log_error("Failed to copy '%' to '%'.\n", source_path, destination_path);
    }
}

#scope_file

#import "Basic";
BG :: #import "Bindings_Generator";
#import "Compiler";
#import "File";
#import "File_Utilities";
#import "Process";

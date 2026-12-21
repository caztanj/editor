#import "Basic";
#import "String";
#import,dir "..";

main :: () {
    version := editor_version_string();
    assert(version == "1", "Expected version '1', got '%'.", version);

    config := editor_default_config();
    config.viewport_width  = 80;
    config.viewport_height = 24;

    editor_context := editor_create(*config);
    assert(editor_context != null, "editor_create returned null.");
    defer editor_destroy(editor_context);

    buffer_index := editor_open_memory(editor_context, "hello.txt", "Hej ");
    assert(buffer_index >= 0, "editor_open_memory failed: %", editor_get_last_error_string(editor_context));

    buffer_name := editor_get_buffer_name_string(editor_context, buffer_index);
    assert(buffer_name == "hello.txt", "Expected buffer name 'hello.txt', got '%'.", buffer_name);

    assert(editor_set_cursor(editor_context, 0, 4), "editor_set_cursor failed.");
    assert(editor_push_text(editor_context, "Jai!"), "editor_push_text failed.");
    assert(editor_push_key(editor_context, .BACKSPACE), "editor_push_key(.BACKSPACE) failed.");
    assert(editor_push_text(editor_context, "?"), "editor_push_text('?') failed.");

    text, copy_ok := editor_copy_buffer_text(editor_context, buffer_index);
    assert(copy_ok, "editor_copy_buffer_text failed.");
    defer free(text);
    assert(text == "Hej Jai?", "Expected buffer text 'Hej Jai?', got '%'.", text);

    position, cursor_ok := editor_get_cursor(editor_context);
    assert(cursor_ok, "editor_get_cursor failed.");
    assert(position.line == 0 && position.column == 8, "Expected cursor (0, 8), got (%, %).", position.line, position.column);

    assert(editor_set_theme(editor_context, "default"), "editor_set_theme('default') failed.");

    frame    := editor_build_frame(editor_context);
    commands := editor_frame_commands(frame);
    assert(commands.count > 0, "Expected non-empty draw command list.");

    found_text_command := false;
    for command: commands {
        if editor_command_kind(command) == .TEXT && contains(editor_command_text(command), "Hej Jai?") {
            resolved_style := editor_resolve_style_rgb(editor_context, editor_command_style(command));
            assert(resolved_style.foreground.red != 0 || resolved_style.foreground.green != 0 || resolved_style.foreground.blue != 0 ||
                   resolved_style.background.red != 0 || resolved_style.background.green != 0 || resolved_style.background.blue != 0,
                   "Expected non-zero resolved style color.");
            found_text_command = true;
            break;
        }
    }

    assert(found_text_command, "Did not find .TEXT draw command containing 'Hej Jai?'.");

    print("Jai bindings smoke test passed (editor version %, % draw commands).\n", version, commands.count);
}

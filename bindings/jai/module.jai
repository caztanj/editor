#module_parameters (LINK_STATIC := true);

#load "bindings.jai";

editor_version_string :: () -> string {
    raw_version := editor_version();
    if !raw_version return "";
    return to_string(raw_version);
}

editor_get_last_error_string :: (editor_context: *Editor_Context) -> string {
    raw_error := editor_get_last_error(editor_context);
    if !raw_error return "";
    return to_string(raw_error);
}

editor_get_buffer_name_string :: (editor_context: *Editor_Context, buffer_index: s32) -> string {
    raw_name := editor_get_buffer_name(editor_context, buffer_index);
    if !raw_name return "";
    return to_string(raw_name);
}

editor_push_text :: (editor_context: *Editor_Context, utf8_text: string) -> bool {
    return editor_push_text(editor_context, utf8_text.data, xx utf8_text.count);
}

editor_push_paste :: (editor_context: *Editor_Context, utf8_text: string) -> bool {
    return editor_push_paste(editor_context, utf8_text.data, xx utf8_text.count);
}

editor_execute_action :: (editor_context: *Editor_Context, action_name: string) -> bool {
    return editor_execute_action(editor_context, temp_c_string(action_name));
}

editor_open_file :: (editor_context: *Editor_Context, path: string) -> s32 {
    return editor_open_file(editor_context, temp_c_string(path));
}

editor_open_memory :: (editor_context: *Editor_Context, name: string, utf8_text: string) -> s32 {
    name_cstring: *u8;
    if name.count > 0 {
        name_cstring = temp_c_string(name);
    }

    return editor_open_memory(editor_context, name_cstring, utf8_text.data, xx utf8_text.count);
}

editor_set_buffer_text :: (editor_context: *Editor_Context, buffer_index: s32, utf8_text: string) -> bool {
    return editor_set_buffer_text(editor_context, buffer_index, utf8_text.data, xx utf8_text.count);
}

editor_copy_buffer_text :: (editor_context: *Editor_Context, buffer_index: s32) -> (text: string, ok: bool) {
    raw_text: *u8;
    raw_length: u64;
    if !editor_copy_buffer_text(editor_context, buffer_index, *raw_text, *raw_length) {
        return "", false;
    }

    defer editor_free_string(raw_text);

    if !raw_text || raw_length == 0 {
        return "", true;
    }

    return copy_string(.{count = xx raw_length, data = raw_text}), true;
}

editor_set_buffer_syntax :: (editor_context: *Editor_Context, buffer_index: s32, syntax_name: string) -> bool {
    syntax_cstring: *u8;
    if syntax_name.count > 0 {
        syntax_cstring = temp_c_string(syntax_name);
    }

    return editor_set_buffer_syntax(editor_context, buffer_index, syntax_cstring);
}

editor_set_workspace_directory :: (editor_context: *Editor_Context, path: string) -> bool {
    return editor_set_workspace_directory(editor_context, temp_c_string(path));
}

editor_set_theme :: (editor_context: *Editor_Context, theme_name: string) -> bool {
    return editor_set_theme(editor_context, temp_c_string(theme_name));
}

editor_set_setting :: (editor_context: *Editor_Context, key: string, value: string) -> bool {
    return editor_set_setting(editor_context, temp_c_string(key), temp_c_string(value));
}

editor_set_keybinding :: (editor_context: *Editor_Context, action_name: string, shortcut: string, add_mode := false) -> bool {
    return editor_set_keybinding(editor_context, temp_c_string(action_name), temp_c_string(shortcut), add_mode);
}

editor_push_key :: (editor_context: *Editor_Context, key: Editor_Key, modifiers: s32 = 0) -> bool {
    return editor_push_key(editor_context, (cast(s32) key) | modifiers);
}

editor_get_cursor :: (editor_context: *Editor_Context) -> (position: Editor_Cursor_Position, ok: bool) {
    position: Editor_Cursor_Position;
    ok := editor_get_cursor(editor_context, *position);
    return position, ok;
}

editor_resolve_style_rgb :: (
    editor_context:       *Editor_Context,
    style:                Editor_Render_Style,
    has_background_style := false,
    background_style:     Editor_Render_Style = .NORMAL,
    line_highlighted     := false
) -> Editor_Resolved_Style {
    return editor_resolve_style_rgb(editor_context, cast(u8) style, has_background_style, cast(u8) background_style, line_highlighted);
}

editor_frame_commands :: (frame: Editor_Frame) -> [] Editor_Draw_Command {
    if !frame.commands || frame.command_count <= 0 return .[];

    commands: [] Editor_Draw_Command;
    commands.data  = frame.commands;
    commands.count = frame.command_count;
    return commands;
}

editor_command_kind :: (command: Editor_Draw_Command) -> Editor_Draw_Command_Kind {
    return cast(Editor_Draw_Command_Kind) command.kind;
}

editor_command_style :: (command: Editor_Draw_Command) -> Editor_Render_Style {
    return cast(Editor_Render_Style) command.style;
}

editor_command_background_style :: (command: Editor_Draw_Command) -> Editor_Render_Style {
    return cast(Editor_Render_Style) command.background_style;
}

editor_command_text :: (command: Editor_Draw_Command) -> string {
    if !command.text || command.text_length <= 0 return "";
    return .{count = command.text_length, data = command.text};
}

editor_command_secondary_text :: (command: Editor_Draw_Command) -> string {
    if !command.secondary_text || command.secondary_text_length <= 0 return "";
    return .{count = command.secondary_text_length, data = command.secondary_text};
}

#scope_module

#import "Basic";

#if OS == .LINUX {
    #library,system,link_always "libpthread";

    #if LINK_STATIC {
        libeditor :: #library "linux/libeditor";
    } else {
        libeditor :: #library,no_static_library "linux/shared/libeditor";
    }
} else #if OS == .MACOS {
    #if LINK_STATIC {
        libeditor :: #library "macos/libeditor";
    } else {
        libeditor :: #library,no_static_library "macos/shared/libeditor";
    }
} else {
    #assert false;
}

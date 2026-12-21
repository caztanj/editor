#define BRACKETED_PASTE_MAXIMUM_BYTES (64 * 1024 * 1024)

void input_event_set_key(Input_Event *output_event, int key) {
    if (key == 0) return;

    output_event->kind = INPUT_EVENT_KEY;
    output_event->key  = key;
}

void input_event_append_unicode_codepoint(Input_Event *output_event, int codepoint) {
    if (codepoint <= 0 || codepoint > 0x10FFFF || (codepoint >= 0xD800 && codepoint <= 0xDFFF)) {
        return;
    }

    u8 encoded_bytes[4];
    int byte_count = 0;

    if (codepoint < 0x80) {
        encoded_bytes[0] = (u8)codepoint;
        byte_count       = 1;
    } else if (codepoint < 0x800) {
        encoded_bytes[0] = (u8)(0xC0 | (codepoint >> 6));
        encoded_bytes[1] = (u8)(0x80 | (codepoint & 0x3F));
        byte_count       = 2;
    } else if (codepoint < 0x10000) {
        encoded_bytes[0] = (u8)(0xE0 | (codepoint >> 12));
        encoded_bytes[1] = (u8)(0x80 | ((codepoint >> 6) & 0x3F));
        encoded_bytes[2] = (u8)(0x80 | (codepoint & 0x3F));
        byte_count       = 3;
    } else {
        encoded_bytes[0] = (u8)(0xF0 | (codepoint >> 18));
        encoded_bytes[1] = (u8)(0x80 | ((codepoint >> 12) & 0x3F));
        encoded_bytes[2] = (u8)(0x80 | ((codepoint >> 6) & 0x3F));
        encoded_bytes[3] = (u8)(0x80 | (codepoint & 0x3F));
        byte_count       = 4;
    }

    if (output_event->utf8_length + byte_count > (int)sizeof(output_event->utf8_bytes)) {
        return;
    }

    output_event->kind = INPUT_EVENT_TEXT;

    for (int i = 0; i < byte_count; i++) {
        output_event->utf8_bytes[output_event->utf8_length++] = encoded_bytes[i];
    }
}

void input_event_set_unicode_codepoints(Input_Event *output_event, const int *codepoints, int codepoint_count) {
    if (!codepoints || codepoint_count <= 0) return;

    for (int i = 0; i < codepoint_count; i++) {
        input_event_append_unicode_codepoint(output_event, codepoints[i]);
    }
}

bool terminal_has_pushed_byte = false;
u8 terminal_pushed_byte       = 0;
bool terminal_pending_eof     = false;

void terminal_unread_byte(u8 byte) {
    terminal_pushed_byte     = byte;
    terminal_has_pushed_byte = true;
}

bool terminal_read_byte(u8 *output_byte, int timeout_milliseconds, bool *output_eof) {
    if (terminal_has_pushed_byte) {
        if (output_byte != NULL) *output_byte = terminal_pushed_byte;
        terminal_has_pushed_byte = false;
        return true;
    }

    if (terminal_pending_eof) {
        terminal_pending_eof = false;
        if (output_eof != NULL) *output_eof = true;
        return false;
    }

    Platform_Read_Result result = platform_terminal_read_byte(output_byte, timeout_milliseconds);

    if (result == PLATFORM_READ_BYTE) {
        return true;
    }

    if (result == PLATFORM_READ_EOF_OR_ERROR && output_eof != NULL) {
        *output_eof = true;
    }

    return false;
}

int terminal_normalize_csi_modifier(int modifier) {
    if (modifier <= 1) return 1;

    int modifier_bits = (modifier - 1) & ~(64 | 128);

    return modifier_bits + 1;
}

int terminal_apply_csi_modifiers(int base_key, int effective_modifier) {
    if (base_key == 0) return 0;

    int bits = (effective_modifier > 1) ? (effective_modifier - 1) : 0;
    int key  = base_key;

    if ((bits & 1) != 0) key |= KEY_MODIFIER_SHIFT;
    if ((bits & 2) != 0) key |= KEY_MODIFIER_ALT;
    if ((bits & 4) != 0) key |= KEY_MODIFIER_CONTROL;
    if ((bits & 8) != 0) key |= KEY_MODIFIER_COMMAND;

    return key;
}

int terminal_parse_non_negative_integer(const char **cursor) {
    if (!cursor || !*cursor) return -1;
    if (**cursor < '0' || **cursor > '9') return -1;

    int value = 0;

    while (**cursor >= '0' && **cursor <= '9') {
        int digit = **cursor - '0';

        if (value <= (INT32_MAX - digit) / 10) {
            value = value * 10 + digit;
        }

        *cursor += 1;
    }

    return value;
}

void terminal_parse_csi_modifier_field(const char *field, int *output_modifier, int *output_event_type) {
    *output_modifier   = 1;
    *output_event_type = 1;

    if (!field) return;

    const char *cursor = field;
    int modifier_value = terminal_parse_non_negative_integer(&cursor);

    if (modifier_value > 0) {
        *output_modifier = modifier_value;
    }

    if (*cursor == ':') {
        cursor += 1;

        int event_type_value = terminal_parse_non_negative_integer(&cursor);

        if (event_type_value > 0) {
            *output_event_type = event_type_value;
        }
    }
}

int terminal_decode_shift_navigation_code(int code) {
    switch (code) {
        case 1: return SHIFT_HOME;
        case 4: return SHIFT_END;
        case 5: return SHIFT_PAGE_UP;
        case 6: return SHIFT_PAGE_DOWN;
        case 7: return SHIFT_HOME;
        case 8: return SHIFT_END;
        default: return 0;
    }
}

int terminal_decode_cursor_key_with_modifier(char final_byte, int raw_modifier) {
    int effective_modifier = terminal_normalize_csi_modifier(raw_modifier);
    int base_key           = 0;

    switch (final_byte) {
        case 'A': base_key = ARROW_UP; break;
        case 'B': base_key = ARROW_DOWN; break;
        case 'C': base_key = ARROW_RIGHT; break;
        case 'D': base_key = ARROW_LEFT; break;
        case 'H': base_key = HOME; break;
        case 'F': base_key = END; break;
        case 'P': base_key = FUNCTION_KEY_1; break;
        case 'Q': base_key = FUNCTION_KEY_2; break;
        case 'R': base_key = FUNCTION_KEY_3; break;
        case 'S': base_key = FUNCTION_KEY_4; break;
        case 'Z': return (effective_modifier == 1 || effective_modifier == 2) ? SHIFT_TAB : 0;
        default:  return 0;
    }

    if ((base_key == HOME || base_key == END) && (effective_modifier == 9 || effective_modifier == 10)) {
        return (effective_modifier == 10) ? (KEY_MODIFIER_SHIFT | base_key) : base_key;
    }

    return terminal_apply_csi_modifiers(base_key, effective_modifier);
}

int terminal_decode_tilde_key_with_modifier(int code, int raw_modifier) {
    int effective_modifier = terminal_normalize_csi_modifier(raw_modifier);

    if (effective_modifier == 2 && code >= 1 && code <= 8) {
        return terminal_decode_shift_navigation_code(code);
    }

    int base_key = 0;

    switch (code) {
        case 1:  base_key = HOME; break;
        case 3:  base_key = DELETE; break;
        case 4:  base_key = END; break;
        case 5:  base_key = PAGE_UP; break;
        case 6:  base_key = PAGE_DOWN; break;
        case 7:  base_key = HOME; break;
        case 8:  base_key = END; break;
        case 15: base_key = FUNCTION_KEY_5; break;
        case 17: base_key = FUNCTION_KEY_6; break;
        case 18: base_key = FUNCTION_KEY_7; break;
        case 19: base_key = FUNCTION_KEY_8; break;
        case 20: base_key = FUNCTION_KEY_9; break;
        case 21: base_key = FUNCTION_KEY_10; break;
        case 23: base_key = FUNCTION_KEY_11; break;
        case 24: base_key = FUNCTION_KEY_12; break;
        default: return 0;
    }

    if ((base_key == HOME || base_key == END) && (effective_modifier == 9 || effective_modifier == 10)) {
        return (effective_modifier == 10) ? (KEY_MODIFIER_SHIFT | base_key) : base_key;
    }

    return terminal_apply_csi_modifiers(base_key, effective_modifier);
}

int terminal_decode_enter_key_with_modifier(int effective_modifier) {
    return terminal_apply_csi_modifiers('\r', effective_modifier);
}

void terminal_decode_kitty_functional_key(int character_code, int raw_modifier, Input_Event *output_event) {
    int effective_modifier = terminal_normalize_csi_modifier(raw_modifier);

    if (character_code >= 57399 && character_code <= 57408) {
        if (effective_modifier == 1) {
            input_event_append_unicode_codepoint(output_event, '0' + (character_code - 57399));
        }

        return;
    }

    switch (character_code) {
        case 57409: if (effective_modifier == 1) input_event_append_unicode_codepoint(output_event, '.'); break;
        case 57410:
            if (effective_modifier == 1) {
                input_event_append_unicode_codepoint(output_event, '/');
            } else if (effective_modifier == 5) {
                input_event_set_key(output_event, CONTROL_KEY('/'));
            } else if (effective_modifier == 9) {
                input_event_set_key(output_event, COMMAND_KEY('/'));
            }
            break;
        case 57411: if (effective_modifier == 1) input_event_append_unicode_codepoint(output_event, '*'); break;
        case 57412: if (effective_modifier == 1) input_event_append_unicode_codepoint(output_event, '-'); break;
        case 57413: if (effective_modifier == 1) input_event_append_unicode_codepoint(output_event, '+'); break;
        case 57414: input_event_set_key(output_event, terminal_decode_enter_key_with_modifier(effective_modifier)); break;
        case 57415: if (effective_modifier == 1) input_event_append_unicode_codepoint(output_event, '='); break;
        case 57416: if (effective_modifier == 1) input_event_append_unicode_codepoint(output_event, ','); break;
        case 57417: input_event_set_key(output_event, terminal_decode_cursor_key_with_modifier('D', raw_modifier)); break;
        case 57418: input_event_set_key(output_event, terminal_decode_cursor_key_with_modifier('C', raw_modifier)); break;
        case 57419: input_event_set_key(output_event, terminal_decode_cursor_key_with_modifier('A', raw_modifier)); break;
        case 57420: input_event_set_key(output_event, terminal_decode_cursor_key_with_modifier('B', raw_modifier)); break;
        case 57421: input_event_set_key(output_event, terminal_decode_tilde_key_with_modifier(5, raw_modifier)); break;
        case 57422: input_event_set_key(output_event, terminal_decode_tilde_key_with_modifier(6, raw_modifier)); break;
        case 57423: input_event_set_key(output_event, terminal_decode_cursor_key_with_modifier('H', raw_modifier)); break;
        case 57424: input_event_set_key(output_event, terminal_decode_cursor_key_with_modifier('F', raw_modifier)); break;
        case 57426: input_event_set_key(output_event, terminal_decode_tilde_key_with_modifier(3, raw_modifier)); break;
        default:    break;
    }
}

void terminal_decode_modified_key_full(int character_code, int shifted_code, int base_layout_code, int raw_modifier, const int *associated_text, int associated_text_count, Input_Event *output_event) {
    if (character_code >= 57344 && character_code <= 57454) {
        terminal_decode_kitty_functional_key(character_code, raw_modifier, output_event);
        return;
    }

    int raw_modifier_bits  = (raw_modifier > 1) ? (raw_modifier - 1) : 0;
    bool caps_lock_active  = (raw_modifier_bits & 64) != 0;
    int effective_modifier = terminal_normalize_csi_modifier(raw_modifier);

    switch (character_code) {
        case 8:
            if (effective_modifier == 1 || effective_modifier == 2) {
                input_event_set_key(output_event, (effective_modifier == 2 && is_keybinding_capture_active()) ? (KEY_MODIFIER_SHIFT | BACKSPACE) : BACKSPACE);
            } else {
                input_event_set_key(output_event, terminal_apply_csi_modifiers(BACKSPACE, effective_modifier));
            }
            return;

        case 9:
            input_event_set_key(output_event, terminal_apply_csi_modifiers('\t', effective_modifier));
            return;

        case 13:
            input_event_set_key(output_event, terminal_decode_enter_key_with_modifier(effective_modifier));
            return;

        case 27:
            input_event_set_key(output_event, (effective_modifier == 1) ? '\x1b' : 0);
            return;

        case 32:
            if (effective_modifier >= 3) {
                input_event_set_key(output_event, terminal_apply_csi_modifiers(' ', effective_modifier));
                return;
            }
            break;

        case 127:
            if (effective_modifier == 1 || effective_modifier == 2) {
                input_event_set_key(output_event, (effective_modifier == 2 && is_keybinding_capture_active()) ? (KEY_MODIFIER_SHIFT | BACKSPACE) : BACKSPACE);
            } else {
                input_event_set_key(output_event, terminal_apply_csi_modifiers(BACKSPACE, effective_modifier));
            }
            return;

        default:
            break;
    }

    if (effective_modifier == 1 || effective_modifier == 2) {
        if (associated_text != NULL && associated_text_count > 0) {
            input_event_set_unicode_codepoints(output_event, associated_text, associated_text_count);
            return;
        }

        int emitted_codepoint = 0;

        if (effective_modifier == 2) {
            if (caps_lock_active && character_code >= 'a' && character_code <= 'z') {
                emitted_codepoint = character_code;
            } else if (shifted_code >= 32) {
                emitted_codepoint = shifted_code;
            } else if (character_code >= 'a' && character_code <= 'z') {
                emitted_codepoint = character_code - 'a' + 'A';
            } else if (character_code >= 32) {
                emitted_codepoint = character_code;
            }
        } else {
            if (caps_lock_active && character_code >= 'a' && character_code <= 'z') {
                emitted_codepoint = character_code - 'a' + 'A';
            } else if (character_code >= 32) {
                emitted_codepoint = character_code;
            }
        }

        if (emitted_codepoint >= 32) {
            input_event_append_unicode_codepoint(output_event, emitted_codepoint);
        }

        return;
    }

    int shortcut_code = character_code;

    if ((shortcut_code < 32 || shortcut_code > 126) && base_layout_code >= 32 && base_layout_code <= 126) {
        shortcut_code = base_layout_code;
    }

    if (effective_modifier == 4) {
        int candidate = 0;

        if (shifted_code == ';' || shifted_code == ':') {
            candidate = ALT_KEY(shifted_code);
        } else if (shortcut_code == ',' && shifted_code == 0) {
            candidate = ALT_KEY(';');
        } else if (shortcut_code >= 'A' && shortcut_code <= 'Z') {
            candidate = ALT_SHIFT_KEY(shortcut_code - 'A' + 'a');
        } else if (shortcut_code >= 'a' && shortcut_code <= 'z') {
            candidate = ALT_SHIFT_KEY(shortcut_code);
        } else if (shifted_code >= 'A' && shifted_code <= 'Z') {
            candidate = ALT_SHIFT_KEY(shifted_code - 'A' + 'a');
        } else if (shifted_code >= 32 && shifted_code <= 126) {
            candidate = ALT_KEY(shifted_code);
        } else if (shortcut_code >= 32 && shortcut_code <= 126) {
            candidate = ALT_KEY(shortcut_code);
        }

        if (candidate != 0 && (is_keybinding_capture_active() || find_action_for_key(candidate) != NULL)) {
            input_event_set_key(output_event, candidate);
            return;
        }

        if (associated_text != NULL && associated_text_count > 0) {
            input_event_set_unicode_codepoints(output_event, associated_text, associated_text_count);
            return;
        }

        input_event_set_key(output_event, candidate);

        return;
    }

    if (effective_modifier == 3) {
        int candidate = 0;

        if (shortcut_code >= 'A' && shortcut_code <= 'Z') {
            int lower = shortcut_code - 'A' + 'a';
            candidate = caps_lock_active ? ALT_KEY(lower) : ALT_SHIFT_KEY(lower);
        } else if (shortcut_code >= 32 && shortcut_code <= 126) {
            candidate = ALT_KEY(shortcut_code);
        }

        if (candidate != 0 && (is_keybinding_capture_active() || find_action_for_key(candidate) != NULL)) {
            input_event_set_key(output_event, candidate);
            return;
        }

        if (associated_text != NULL && associated_text_count > 0) {
            input_event_set_unicode_codepoints(output_event, associated_text, associated_text_count);
            return;
        }

        input_event_set_key(output_event, candidate);

        return;
    }

    if (effective_modifier == 6) {
        int candidate = 0;

        if (shifted_code == ';' || shifted_code == ':') {
            candidate = CONTROL_KEY(shifted_code);
        } else if (shortcut_code == ',' && shifted_code == 0) {
            candidate = CONTROL_KEY(';');
        } else if (shortcut_code == '7' && shifted_code == 0) {
            candidate = CONTROL_KEY('/');
        } else if (shortcut_code >= 'A' && shortcut_code <= 'Z') {
            candidate = CONTROL_SHIFT_KEY(shortcut_code - 'A' + 'a');
        } else if (shortcut_code >= 'a' && shortcut_code <= 'z') {
            candidate = CONTROL_SHIFT_KEY(shortcut_code);
        } else if (shifted_code >= 'A' && shifted_code <= 'Z') {
            candidate = CONTROL_SHIFT_KEY(shifted_code - 'A' + 'a');
        } else if (shifted_code >= 32 && shifted_code <= 126) {
            candidate = CONTROL_KEY(shifted_code);
        } else if (shortcut_code >= 32 && shortcut_code <= 126) {
            candidate = CONTROL_KEY(shortcut_code);
        }

        input_event_set_key(output_event, candidate);

        return;
    }

    if (effective_modifier == 5) {
        int candidate = 0;

        if (shortcut_code >= 'A' && shortcut_code <= 'Z') {
            int lower = shortcut_code - 'A' + 'a';
            candidate = caps_lock_active ? CONTROL_KEY(lower) : CONTROL_SHIFT_KEY(lower);
        } else if (shortcut_code >= 'a' && shortcut_code <= 'z') {
            candidate = CONTROL_KEY(shortcut_code);
        } else if (shortcut_code >= 32 && shortcut_code <= 126) {
            candidate = CONTROL_KEY(shortcut_code);
        }

        input_event_set_key(output_event, candidate);

        return;
    }

    if (effective_modifier == 10) {
        int candidate = 0;

        if (shifted_code == ';' || shifted_code == ':') {
            candidate = COMMAND_KEY(shifted_code);
        } else if (shortcut_code == ',' && shifted_code == 0) {
            candidate = COMMAND_KEY(';');
        } else if (shortcut_code == '7' && shifted_code == 0) {
            candidate = COMMAND_KEY('/');
        } else if (shortcut_code >= 'A' && shortcut_code <= 'Z') {
            candidate = COMMAND_SHIFT_KEY(shortcut_code - 'A' + 'a');
        } else if (shortcut_code >= 'a' && shortcut_code <= 'z') {
            candidate = COMMAND_SHIFT_KEY(shortcut_code);
        } else if (shifted_code >= 'A' && shifted_code <= 'Z') {
            candidate = COMMAND_SHIFT_KEY(shifted_code - 'A' + 'a');
        } else if (shifted_code >= 32 && shifted_code <= 126) {
            candidate = COMMAND_KEY(shifted_code);
        } else if (shortcut_code >= 32 && shortcut_code <= 126) {
            candidate = COMMAND_KEY(shortcut_code);
        }

        input_event_set_key(output_event, candidate);

        return;
    }

    if (effective_modifier == 9) {
        int candidate = 0;

        if (shortcut_code >= 'A' && shortcut_code <= 'Z') {
            int lower = shortcut_code - 'A' + 'a';
            candidate = caps_lock_active ? COMMAND_KEY(lower) : COMMAND_SHIFT_KEY(lower);
        } else if (shortcut_code >= 32 && shortcut_code <= 126) {
            candidate = COMMAND_KEY(shortcut_code);
        }

        input_event_set_key(output_event, candidate);

        return;
    }

    if (effective_modifier >= 3 && shortcut_code >= 32 && shortcut_code <= 126) {
        int base_character = shortcut_code;

        if (base_character >= 'A' && base_character <= 'Z') {
            base_character = base_character - 'A' + 'a';
        }

        input_event_set_key(output_event, terminal_apply_csi_modifiers(base_character, effective_modifier));
    }
}

void terminal_decode_mouse_button_code(int button_code, int x, int y, bool is_release, bool is_legacy, Input_Event *output_event) {
    if ((button_code & 128) != 0) return;

    bool shift   = (button_code & 4) != 0;
    bool alt     = (button_code & 8) != 0;
    bool control = (button_code & 16) != 0;
    bool motion  = (button_code & 32) != 0;
    bool wheel   = (button_code & 64) != 0;
    int low_bits = button_code & 3;

    Mouse_Button button = MOUSE_BUTTON_NONE;

    if (low_bits == 0) {
        button = MOUSE_BUTTON_LEFT;
    } else if (low_bits == 1) {
        button = MOUSE_BUTTON_MIDDLE;
    } else if (low_bits == 2) {
        button = MOUSE_BUTTON_RIGHT;
    }

    Mouse_Event event = {
        .x                    = x,
        .y                    = y,
        .precise_x            = (float32)x + 0.5f,
        .precise_y            = (float32)y + 0.5f,
        .wheel_delta          = wheel ? 1.0f : 0.0f,
        .has_precise_position = false,
        .shift                = shift,
        .alt                  = alt,
        .control              = control,
    };

    if (wheel) {
        if (low_bits == 0) {
            event.kind = MOUSE_EVENT_WHEEL_UP;
        } else if (low_bits == 1) {
            event.kind = MOUSE_EVENT_WHEEL_DOWN;
        } else if (low_bits == 2) {
            event.kind = MOUSE_EVENT_WHEEL_LEFT;
        } else {
            event.kind = MOUSE_EVENT_WHEEL_RIGHT;
        }
    } else if (is_release || (is_legacy && low_bits == 3)) {
        event.kind   = MOUSE_EVENT_RELEASE;
        event.button = button;
    } else if (motion) {
        event.kind   = MOUSE_EVENT_DRAG;
        event.button = button;
    } else {
        event.kind   = MOUSE_EVENT_PRESS;
        event.button = button;
    }

    output_event->kind  = INPUT_EVENT_MOUSE;
    output_event->mouse = event;
}

void terminal_read_bracketed_paste_sequence(Input_Event *output_event) {
    String pasted         = string_new();
    const u8 end_marker[] = { '\x1b', '[', '2', '0', '1', '~' };
    int matched_length    = 0;

    bool reached_eof = false;

    for (;;) {
        u8 current_byte = 0;

        if (!terminal_read_byte(&current_byte, 1000, &reached_eof)) {
            if (reached_eof) {
                terminal_pending_eof = true;
            }
            break;
        }

        if (current_byte == end_marker[matched_length]) {
            matched_length += 1;

            if (matched_length == (int)sizeof(end_marker)) {
                matched_length = 0;
                break;
            }

            continue;
        }

        if (matched_length > 0) {
            for (int i = 0; i < matched_length; i++) {
                if (pasted.count < BRACKETED_PASTE_MAXIMUM_BYTES) {
                    string_append_byte(&pasted, end_marker[i]);
                }
            }

            matched_length = 0;
        }

        if (current_byte == end_marker[0]) {
            matched_length = 1;
        } else if (pasted.count < BRACKETED_PASTE_MAXIMUM_BYTES) {
            string_append_byte(&pasted, current_byte);
        }
    }

    for (int i = 0; i < matched_length; i++) {
        if (pasted.count < BRACKETED_PASTE_MAXIMUM_BYTES) {
            string_append_byte(&pasted, end_marker[i]);
        }
    }

    output_event->kind        = INPUT_EVENT_PASTE;
    output_event->pasted_text = pasted;
}

void terminal_parse_control_sequence(Input_Event *output_event) {
    char sequence[64];
    int length = 0;

    bool overflowed = false;

    while (length < (int)sizeof(sequence) - 1) {
        u8 byte = 0;

        if (!terminal_read_byte(&byte, 50, NULL)) {
            output_event->kind = INPUT_EVENT_NONE;
            return;
        }

        sequence[length++] = (char)byte;

        if (byte >= 0x40 && byte <= 0x7e) break;
    }

    if (length == (int)sizeof(sequence) - 1 && (sequence[length - 1] < 0x40 || sequence[length - 1] > 0x7e)) {
        overflowed = true;

        for (;;) {
            u8 drain_byte = 0;

            if (!terminal_read_byte(&drain_byte, 50, NULL)) {
                output_event->kind = INPUT_EVENT_NONE;
                return;
            }

            if (drain_byte >= 0x40 && drain_byte <= 0x7e) break;
        }
    }

    if (overflowed) {
        output_event->kind = INPUT_EVENT_NONE;
        return;
    }

    sequence[length] = '\0';
    char final_byte  = sequence[length - 1];

    if (length == 1) {
        if (final_byte == 'M') {
            u8 button_byte = 0;
            u8 column_byte = 0;
            u8 row_byte    = 0;

            if (!terminal_read_byte(&button_byte, 50, NULL) || !terminal_read_byte(&column_byte, 50, NULL) || !terminal_read_byte(&row_byte, 50, NULL)) {
                return;
            }

            terminal_decode_mouse_button_code((int)button_byte - 32, (int)column_byte - 33, (int)row_byte - 33, false, true, output_event);

            return;
        }

        switch (final_byte) {
            case 'A': input_event_set_key(output_event, ARROW_UP); break;
            case 'B': input_event_set_key(output_event, ARROW_DOWN); break;
            case 'C': input_event_set_key(output_event, ARROW_RIGHT); break;
            case 'D': input_event_set_key(output_event, ARROW_LEFT); break;
            case 'H': input_event_set_key(output_event, HOME); break;
            case 'F': input_event_set_key(output_event, END); break;
            case 'Z': input_event_set_key(output_event, SHIFT_TAB); break;
            case 'a': input_event_set_key(output_event, SHIFT_ARROW_UP); break;
            case 'b': input_event_set_key(output_event, SHIFT_ARROW_DOWN); break;
            case 'c': input_event_set_key(output_event, SHIFT_ARROW_RIGHT); break;
            case 'd': input_event_set_key(output_event, SHIFT_ARROW_LEFT); break;
            default:  break;
        }

        return;
    }

    if (sequence[0] == '<' && (final_byte == 'M' || final_byte == 'm')) {
        int button_code = 0;
        int column      = 0;
        int row         = 0;

        if (sscanf(sequence + 1, "%d;%d;%d", &button_code, &column, &row) == 3) {
            terminal_decode_mouse_button_code(button_code, column - 1, row - 1, final_byte == 'm', false, output_event);
        }

        return;
    }

    if (final_byte == '$') {
        input_event_set_key(output_event, terminal_decode_shift_navigation_code(atoi(sequence)));
        return;
    }

    if (final_byte == 'u') {
        const char *cursor   = sequence;
        int character_code   = terminal_parse_non_negative_integer(&cursor);
        int shifted_code     = 0;
        int base_layout_code = 0;

        if (character_code <= 0) return;

        if (*cursor == ':') {
            cursor += 1;

            int parsed_shifted = terminal_parse_non_negative_integer(&cursor);

            if (parsed_shifted > 0) {
                shifted_code = parsed_shifted;
            }
        }

        if (*cursor == ':') {
            cursor += 1;

            int parsed_base = terminal_parse_non_negative_integer(&cursor);

            if (parsed_base > 0) {
                base_layout_code = parsed_base;
            }
        }

        while (*cursor != '\0' && *cursor != ';') {
            cursor += 1;
        }

        int raw_modifier = 1;
        int event_type   = 1;

        if (*cursor == ';') {
            cursor += 1;

            terminal_parse_csi_modifier_field(cursor, &raw_modifier, &event_type);

            while (*cursor != '\0' && *cursor != ';') {
                cursor += 1;
            }
        }

        int associated_text[8];
        int associated_text_count = 0;

        if (*cursor == ';') {
            cursor += 1;

            while (*cursor != '\0' && *cursor != final_byte && associated_text_count < 8) {
                int text_codepoint = terminal_parse_non_negative_integer(&cursor);

                if (text_codepoint > 0) {
                    associated_text[associated_text_count++] = text_codepoint;
                }

                if (*cursor == ':') {
                    cursor += 1;
                    continue;
                }

                break;
            }
        }

        if (event_type == 3) return;

        terminal_decode_modified_key_full(character_code, shifted_code, base_layout_code, raw_modifier, associated_text, associated_text_count, output_event);

        return;
    }

    if (final_byte == '~') {
        int first_parameter  = 0;
        int second_parameter = 0;
        int character_code   = 0;

        if (sscanf(sequence, "%d;%d;%d", &first_parameter, &second_parameter, &character_code) == 3 && first_parameter == 27) {
            terminal_decode_modified_key_full(character_code, 0, 0, second_parameter, NULL, 0, output_event);
            return;
        }

        const char *cursor = sequence;
        int parsed_code    = terminal_parse_non_negative_integer(&cursor);
        int code           = (parsed_code >= 0) ? parsed_code : 0;
        int raw_modifier   = 1;
        int event_type     = 1;

        if (*cursor == ';') {
            cursor += 1;
            terminal_parse_csi_modifier_field(cursor, &raw_modifier, &event_type);
        } else if (*cursor != '~' && *cursor != '\0') {
            return;
        }

        if (event_type == 3) return;

        if (code == 200) {
            terminal_read_bracketed_paste_sequence(output_event);
            return;
        }

        if (code == 201) return;

        input_event_set_key(output_event, terminal_decode_tilde_key_with_modifier(code, raw_modifier));

        return;
    }

    const char *cursor = sequence;
    int parameter      = terminal_parse_non_negative_integer(&cursor);

    if ((parameter >= 0 || cursor == sequence) && *cursor == ';') {
        cursor += 1;

        int raw_modifier = 1;
        int event_type   = 1;

        terminal_parse_csi_modifier_field(cursor, &raw_modifier, &event_type);

        if (event_type == 3) return;

        input_event_set_key(output_event, terminal_decode_cursor_key_with_modifier(final_byte, raw_modifier));
    }
}

void terminal_parse_escape_sequence(Input_Event *output_event) {
    u8 first_byte = 0;

    if (!terminal_read_byte(&first_byte, 50, NULL)) {
        input_event_set_key(output_event, '\x1b');
        return;
    }

    if (first_byte == '[') {
        terminal_parse_control_sequence(output_event);
        return;
    }

    if (first_byte == 'O') {
        u8 second_byte = 0;

        if (!terminal_read_byte(&second_byte, 50, NULL)) {
            input_event_set_key(output_event, '\x1b');
            return;
        }

        if (second_byte == '2') {
            u8 third_byte = 0;

            if (!terminal_read_byte(&third_byte, 50, NULL)) return;

            switch (third_byte) {
                case 'H': input_event_set_key(output_event, SHIFT_HOME); break;
                case 'F': input_event_set_key(output_event, SHIFT_END); break;
                case 'A': input_event_set_key(output_event, SHIFT_ARROW_UP); break;
                case 'B': input_event_set_key(output_event, SHIFT_ARROW_DOWN); break;
                case 'C': input_event_set_key(output_event, SHIFT_ARROW_RIGHT); break;
                case 'D': input_event_set_key(output_event, SHIFT_ARROW_LEFT); break;
                case 'P': input_event_set_key(output_event, KEY_MODIFIER_SHIFT | FUNCTION_KEY_1); break;
                case 'Q': input_event_set_key(output_event, KEY_MODIFIER_SHIFT | FUNCTION_KEY_2); break;
                case 'R': input_event_set_key(output_event, KEY_MODIFIER_SHIFT | FUNCTION_KEY_3); break;
                case 'S': input_event_set_key(output_event, KEY_MODIFIER_SHIFT | FUNCTION_KEY_4); break;
                default:  break;
            }

            return;
        }

        if (second_byte == '3') {
            u8 third_byte = 0;

            if (!terminal_read_byte(&third_byte, 50, NULL)) return;

            switch (third_byte) {
                case 'A': input_event_set_key(output_event, ALT_ARROW_UP); break;
                case 'B': input_event_set_key(output_event, ALT_ARROW_DOWN); break;
                case 'C': input_event_set_key(output_event, ALT_ARROW_RIGHT); break;
                case 'D': input_event_set_key(output_event, ALT_ARROW_LEFT); break;
                case 'P': input_event_set_key(output_event, KEY_MODIFIER_ALT | FUNCTION_KEY_1); break;
                case 'Q': input_event_set_key(output_event, KEY_MODIFIER_ALT | FUNCTION_KEY_2); break;
                case 'R': input_event_set_key(output_event, KEY_MODIFIER_ALT | FUNCTION_KEY_3); break;
                case 'S': input_event_set_key(output_event, KEY_MODIFIER_ALT | FUNCTION_KEY_4); break;
                default:  break;
            }

            return;
        }

        if (second_byte == '4') {
            u8 third_byte = 0;

            if (!terminal_read_byte(&third_byte, 50, NULL)) return;

            switch (third_byte) {
                case 'A': input_event_set_key(output_event, ALT_SHIFT_ARROW_UP); break;
                case 'B': input_event_set_key(output_event, ALT_SHIFT_ARROW_DOWN); break;
                case 'C': input_event_set_key(output_event, ALT_SHIFT_ARROW_RIGHT); break;
                case 'D': input_event_set_key(output_event, ALT_SHIFT_ARROW_LEFT); break;
                case 'P': input_event_set_key(output_event, KEY_MODIFIER_ALT | KEY_MODIFIER_SHIFT | FUNCTION_KEY_1); break;
                case 'Q': input_event_set_key(output_event, KEY_MODIFIER_ALT | KEY_MODIFIER_SHIFT | FUNCTION_KEY_2); break;
                case 'R': input_event_set_key(output_event, KEY_MODIFIER_ALT | KEY_MODIFIER_SHIFT | FUNCTION_KEY_3); break;
                case 'S': input_event_set_key(output_event, KEY_MODIFIER_ALT | KEY_MODIFIER_SHIFT | FUNCTION_KEY_4); break;
                default:  break;
            }

            return;
        }

        switch (second_byte) {
            case 'H': input_event_set_key(output_event, HOME); break;
            case 'F': input_event_set_key(output_event, END); break;
            case 'C': input_event_set_key(output_event, ARROW_RIGHT); break;
            case 'D': input_event_set_key(output_event, ARROW_LEFT); break;
            case 'A': input_event_set_key(output_event, ARROW_UP); break;
            case 'B': input_event_set_key(output_event, ARROW_DOWN); break;
            case 'P': input_event_set_key(output_event, FUNCTION_KEY_1); break;
            case 'Q': input_event_set_key(output_event, FUNCTION_KEY_2); break;
            case 'R': input_event_set_key(output_event, FUNCTION_KEY_3); break;
            case 'S': input_event_set_key(output_event, FUNCTION_KEY_4); break;
            default:  break;
        }

        return;
    }

    if (first_byte == '\x1b') {
        u8 second_byte = 0;

        if (!terminal_read_byte(&second_byte, 50, NULL)) {
            input_event_set_key(output_event, '\x1b');
            return;
        }

        if (second_byte == '[') {
            u8 third_byte = 0;

            if (!terminal_read_byte(&third_byte, 50, NULL)) return;

            switch (third_byte) {
                case 'A': input_event_set_key(output_event, ALT_ARROW_UP); break;
                case 'B': input_event_set_key(output_event, ALT_ARROW_DOWN); break;
                case 'C': input_event_set_key(output_event, ALT_ARROW_RIGHT); break;
                case 'D': input_event_set_key(output_event, ALT_ARROW_LEFT); break;
                case 'a': input_event_set_key(output_event, ALT_SHIFT_ARROW_UP); break;
                case 'b': input_event_set_key(output_event, ALT_SHIFT_ARROW_DOWN); break;
                case 'c': input_event_set_key(output_event, ALT_SHIFT_ARROW_RIGHT); break;
                case 'd': input_event_set_key(output_event, ALT_SHIFT_ARROW_LEFT); break;
                default:  break;
            }
        }

        return;
    }

    if (first_byte >= 'A' && first_byte <= 'Z') {
        input_event_set_key(output_event, ALT_SHIFT_KEY(first_byte - 'A' + 'a'));
        return;
    }

#if defined(__APPLE__)
    if (first_byte == 'b') {
        input_event_set_key(output_event, ALT_ARROW_LEFT);
        return;
    }

    if (first_byte == 'f') {
        input_event_set_key(output_event, ALT_ARROW_RIGHT);
        return;
    }
#endif

    if (first_byte == '\r' || first_byte == '\n') {
        input_event_set_key(output_event, ALT_ENTER);
        return;
    }

    if (first_byte == '\x7f' || first_byte == '\b') {
        input_event_set_key(output_event, ALT_BACKSPACE);
        return;
    }

    if (first_byte >= 32 && first_byte <= 126) {
        input_event_set_key(output_event, ALT_KEY(first_byte));
    }
}

bool terminal_input_has_pending_events(void) {
    return platform_terminal_has_pending_input();
}

bool terminal_input_poll_event(Input_Event *output_event, bool wait) {
    if (!output_event) return false;

    *output_event = (Input_Event) { 0 };

    if (!platform_terminal_has_buffered_input()) {
        if (consume_window_resize()) {
            output_event->kind            = INPUT_EVENT_RESIZE;
            output_event->viewport_width  = window_width;
            output_event->viewport_height = window_height;

            return true;
        }

        if (platform_consume_main_thread_wakeup() || platform_file_watcher_has_pending_events()) {
            output_event->kind = INPUT_EVENT_WAKEUP;
            return true;
        }
    }

    u8 first_byte   = 0;
    bool eof_reached = false;
    int timeout     = wait ? -1 : 0;

    while (!terminal_read_byte(&first_byte, timeout, &eof_reached)) {
        if (eof_reached) {
            output_event->kind = INPUT_EVENT_EOF;
            return true;
        }

        if (!wait) {
            return false;
        }

        if (consume_window_resize()) {
            output_event->kind            = INPUT_EVENT_RESIZE;
            output_event->viewport_width  = window_width;
            output_event->viewport_height = window_height;

            return true;
        }

        if (platform_consume_main_thread_wakeup() || platform_file_watcher_has_pending_events()) {
            output_event->kind = INPUT_EVENT_WAKEUP;
            return true;
        }
    }

    if (first_byte == '\x1b') {
        terminal_parse_escape_sequence(output_event);
        return output_event->kind != INPUT_EVENT_NONE;
    }

    if (first_byte == '\r') {
        input_event_set_key(output_event, '\r');
        return true;
    }

    if (first_byte == '\t') {
        input_event_set_key(output_event, '\t');
        return true;
    }

    if (first_byte == 127) {
        input_event_set_key(output_event, BACKSPACE);
        return true;
    }

    if (first_byte == 0) {
        input_event_set_key(output_event, CONTROL_KEY(' '));
        return true;
    }

    if (first_byte >= 1 && first_byte <= 26) {
        input_event_set_key(output_event, CONTROL_KEY('a' + (first_byte - 1)));
        return true;
    }

    if (first_byte == 31) {
        input_event_set_key(output_event, CONTROL_KEY('/'));
        return true;
    }

    if (first_byte >= 32 && first_byte <= 126) {
        output_event->kind          = INPUT_EVENT_TEXT;
        output_event->utf8_bytes[0] = first_byte;
        output_event->utf8_length   = 1;

        return true;
    }

    if (first_byte >= 0x80) {
        int expected_length = 1;

        if ((first_byte & 0xE0) == 0xC0) {
            expected_length = 2;
        } else if ((first_byte & 0xF0) == 0xE0) {
            expected_length = 3;
        } else if ((first_byte & 0xF8) == 0xF0) {
            expected_length = 4;
        } else {
            return false;
        }

        output_event->utf8_bytes[0] = first_byte;

        int byte_count = 1;

        while (byte_count < expected_length) {
            u8 continuation_byte = 0;

            if (!terminal_read_byte(&continuation_byte, 50, NULL)) {
                return false;
            }

            if ((continuation_byte & 0xC0) != 0x80) {
                terminal_unread_byte(continuation_byte);
                return false;
            }

            output_event->utf8_bytes[byte_count++] = continuation_byte;
        }

        String sequence = { .data = output_event->utf8_bytes, .count = byte_count };
        int validated_length = 0;

        if (!validate_utf8_sequence(sequence, 0, &validated_length) || validated_length != byte_count) {
            return false;
        }

        output_event->kind        = INPUT_EVENT_TEXT;
        output_event->utf8_length = byte_count;

        return true;
    }

    return false;
}

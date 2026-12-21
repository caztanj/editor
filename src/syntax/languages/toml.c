const char *const toml_extensions[] = {
    ".toml",
};

const char *const toml_keywords[] = {
    "false",
    "inf",
    "nan",
    "true",
};

int toml_scan_single_line_string(String line, int start_index, u8 quote, u8 *output_tokens) {
    int index = start_index + 1;

    while (index < line.count) {
        if (quote == '"' && line.data[index] == '\\' && index + 1 < line.count) {
            index += 2;
            continue;
        }

        if (line.data[index] == quote) {
            index += 1;
            break;
        }

        index += 1;
    }

    fill_syntax_tokens(output_tokens, start_index, index - start_index, SYNTAX_TOKEN_STRING);

    return index;
}

Syntax_Line_State toml_highlight_line(const Syntax_Definition *syntax, String line, Syntax_Line_State state, u8 *output_tokens) {
    int index = 0;

    if (state.kind == SYNTAX_STATE_NORMAL) {
        while (index < line.count && (line.data[index] == ' ' || line.data[index] == '\t')) {
            index += 1;
        }

        if (index < line.count && line.data[index] == '[') {
            int header_start = index;
            bool is_array    = (index + 1 < line.count && line.data[index + 1] == '[');

            index += is_array ? 2 : 1;

            while (index < line.count) {
                if (is_array && line_matches_at(line, index, "]]")) {
                    index += 2;
                    break;
                }

                if (!is_array && line.data[index] == ']') {
                    index += 1;
                    break;
                }

                index += 1;
            }

            fill_syntax_tokens(output_tokens, header_start, index - header_start, SYNTAX_TOKEN_PREPROCESSOR);
        } else if (index < line.count && line.data[index] != '#') {
            int scan           = index;
            int equal_position = -1;
            u8  active_quote   = 0;

            while (scan < line.count) {
                u8 scan_byte = line.data[scan];

                if (active_quote != 0) {
                    if (active_quote == '"' && scan_byte == '\\' && scan + 1 < line.count) {
                        scan += 2;
                        continue;
                    }

                    if (scan_byte == active_quote) {
                        active_quote = 0;
                    }
                } else {
                    if (scan_byte == '"' || scan_byte == '\'') {
                        active_quote = scan_byte;
                    } else if (scan_byte == '=') {
                        equal_position = scan;
                        break;
                    } else if (scan_byte == '#') {
                        break;
                    }
                }

                scan += 1;
            }

            if (equal_position > index) {
                int key_end = equal_position;

                while (key_end > index && (line.data[key_end - 1] == ' ' || line.data[key_end - 1] == '\t')) {
                    key_end -= 1;
                }

                if (key_end > index) {
                    fill_syntax_tokens(output_tokens, index, key_end - index, SYNTAX_TOKEN_TYPE);
                }

                index = equal_position + 1;
            }
        }
    }

    while (index < line.count) {
        if (state.kind == SYNTAX_STATE_MULTILINE_STRING) {
            const char *closing = (state.delimiter == '"') ? "\"\"\"" : "'''";

            if (state.delimiter == '"' && line.data[index] == '\\') {
                int step = (index + 1 < line.count) ? 2 : 1;

                fill_syntax_tokens(output_tokens, index, step, SYNTAX_TOKEN_STRING);

                index += step;
            } else if (line_matches_at(line, index, closing)) {
                fill_syntax_tokens(output_tokens, index, 3, SYNTAX_TOKEN_STRING);

                index += 3;

                state.kind       = SYNTAX_STATE_NORMAL;
                state.delimiter  = 0;
            } else {
                fill_syntax_tokens(output_tokens, index, 1, SYNTAX_TOKEN_STRING);
                index += 1;
            }

            continue;
        }

        u8 byte = line.data[index];

        if (byte == '#') {
            fill_syntax_tokens(output_tokens, index, line.count - index, SYNTAX_TOKEN_COMMENT);
            break;
        }

        if (line_matches_at(line, index, "\"\"\"")) {
            fill_syntax_tokens(output_tokens, index, 3, SYNTAX_TOKEN_STRING);

            index += 3;

            state.kind       = SYNTAX_STATE_MULTILINE_STRING;
            state.delimiter  = '"';

            continue;
        }

        if (line_matches_at(line, index, "'''")) {
            fill_syntax_tokens(output_tokens, index, 3, SYNTAX_TOKEN_STRING);

            index += 3;

            state.kind       = SYNTAX_STATE_MULTILINE_STRING;
            state.delimiter  = '\'';

            continue;
        }

        if (byte == '"' || byte == '\'') {
            index = toml_scan_single_line_string(line, index, byte, output_tokens);
            continue;
        }

        bool previous_was_identifier = (index > 0 && is_syntax_identifier_character(line.data[index - 1]));

        if (!previous_was_identifier && (byte == '+' || byte == '-') && index + 1 < line.count && is_syntax_digit(line.data[index + 1])) {
            fill_syntax_tokens(output_tokens, index, 1, SYNTAX_TOKEN_NUMBER);

            index = syntax_scan_number(line, index + 1, output_tokens);

            continue;
        }

        if (!previous_was_identifier && is_syntax_digit(byte)) {
            index = syntax_scan_number(line, index, output_tokens);
            continue;
        }

        if (is_syntax_identifier_start(byte)) {
            int word_start = index;

            index += 1;

            while (index < line.count && is_syntax_identifier_character(line.data[index])) {
                index += 1;
            }

            if (!previous_was_identifier) {
                String word = slice(line, word_start, index - word_start);
                syntax_highlight_word(syntax, word, word_start, false, output_tokens);
            }

            continue;
        }

        index += 1;
    }

    return state;
}

const Syntax_Definition toml_syntax_definition = {
    .name                 = "TOML",
    .extensions           = toml_extensions,
    .extension_count      = (int)(sizeof(toml_extensions) / sizeof(toml_extensions[0])),
    .single_line_comment  = "#",
    .highlight_strings    = true,
    .highlight_characters = true,
    .highlight_numbers    = true,
    .keywords             = toml_keywords,
    .keyword_count        = (int)(sizeof(toml_keywords) / sizeof(toml_keywords[0])),
    .highlight_line       = toml_highlight_line,
};

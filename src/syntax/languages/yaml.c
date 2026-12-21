const char *const yaml_extensions[] = {
    ".yml",
    ".yaml",
};

const char *const yaml_keywords[] = {
    "False",
    "Null",
    "True",
    "false",
    "null",
    "true",
};

Syntax_Line_State yaml_highlight_line(const Syntax_Definition *syntax, String line, Syntax_Line_State state, u8 *output_tokens) {
    if (line.count >= 3 && (line_matches_at(line, 0, "---") || line_matches_at(line, 0, "...")) && (line.count == 3 || line.data[3] == ' ' || line.data[3] == '\t')) {
        fill_syntax_tokens(output_tokens, 0, 3, SYNTAX_TOKEN_PREPROCESSOR);
        return state;
    }

    int index = 0;

    while (index < line.count && (line.data[index] == ' ' || line.data[index] == '\t')) {
        index += 1;
    }

    if (index < line.count && line.data[index] == '-' && (index + 1 == line.count || line.data[index + 1] == ' ' || line.data[index + 1] == '\t')) {
        fill_syntax_tokens(output_tokens, index, 1, SYNTAX_TOKEN_PREPROCESSOR);

        index += 1;

        while (index < line.count && (line.data[index] == ' ' || line.data[index] == '\t')) {
            index += 1;
        }
    }

    if (index < line.count && line.data[index] != '#') {
        int scan           = index;
        int colon_position = -1;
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
                } else if (scan_byte == ':' && (scan + 1 == line.count || line.data[scan + 1] == ' ' || line.data[scan + 1] == '\t')) {
                    colon_position = scan;
                    break;
                } else if (scan_byte == '#' && (scan == 0 || line.data[scan - 1] == ' ' || line.data[scan - 1] == '\t')) {
                    break;
                }
            }

            scan += 1;
        }

        if (colon_position > index) {
            fill_syntax_tokens(output_tokens, index, colon_position - index, SYNTAX_TOKEN_TYPE);
            index = colon_position + 1;
        }
    }

    while (index < line.count) {
        u8 byte = line.data[index];

        if (byte == '#' && (index == 0 || line.data[index - 1] == ' ' || line.data[index - 1] == '\t')) {
            fill_syntax_tokens(output_tokens, index, line.count - index, SYNTAX_TOKEN_COMMENT);
            break;
        }

        if (byte == '"' || byte == '\'') {
            index = syntax_scan_quoted_string(line, index, output_tokens);
            continue;
        }

        if ((byte == '&' || byte == '*' || byte == '!') && index + 1 < line.count && !is_ascii_space((char)line.data[index + 1])) {
            int tag_start = index;

            index += 1;

            while (index < line.count && !is_ascii_space((char)line.data[index]) && line.data[index] != ',') {
                index += 1;
            }

            fill_syntax_tokens(output_tokens, tag_start, index - tag_start, SYNTAX_TOKEN_PREPROCESSOR);

            continue;
        }

        bool previous_was_identifier = (index > 0 && is_syntax_identifier_character(line.data[index - 1]));

        if (!previous_was_identifier && (byte == '-' || byte == '+') && index + 1 < line.count && is_syntax_digit(line.data[index + 1])) {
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

const Syntax_Definition yaml_syntax_definition = {
    .name                 = "YAML",
    .extensions           = yaml_extensions,
    .extension_count      = (int)(sizeof(yaml_extensions) / sizeof(yaml_extensions[0])),
    .single_line_comment  = "#",
    .highlight_strings    = true,
    .highlight_characters = true,
    .highlight_numbers    = true,
    .keywords             = yaml_keywords,
    .keyword_count        = (int)(sizeof(yaml_keywords) / sizeof(yaml_keywords[0])),
    .highlight_line       = yaml_highlight_line,
};

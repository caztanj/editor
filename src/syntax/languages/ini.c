const char *const ini_extensions[] = {
    ".ini",
    ".cfg",
    ".conf",
    ".env",
};

const char *const ini_filenames[] = {
    ".env",
    ".editorconfig",
    ".gitconfig",
};

const char *const ini_keywords[] = {
    "false",
    "no",
    "off",
    "on",
    "true",
    "yes",
};

Syntax_Line_State ini_highlight_line(const Syntax_Definition *syntax, String line, Syntax_Line_State state, u8 *output_tokens) {
    int index = 0;

    while (index < line.count && (line.data[index] == ' ' || line.data[index] == '\t')) {
        index += 1;
    }

    if (index < line.count && line.data[index] == '[') {
        int section_start = index;

        while (index < line.count && line.data[index] != ']') {
            index += 1;
        }

        if (index < line.count && line.data[index] == ']') {
            index += 1;
        }

        fill_syntax_tokens(output_tokens, section_start, index - section_start, SYNTAX_TOKEN_PREPROCESSOR);
    } else if (index < line.count && line.data[index] != ';' && line.data[index] != '#') {
        int equal_position = -1;

        for (int scan = index; scan < line.count; scan++) {
            u8 scan_byte = line.data[scan];

            if (scan_byte == ';' || scan_byte == '#') break;

            if (scan_byte == '=') {
                equal_position = scan;
                break;
            }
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

    while (index < line.count) {
        u8 byte = line.data[index];

        if (byte == ';' || byte == '#') {
            fill_syntax_tokens(output_tokens, index, line.count - index, SYNTAX_TOKEN_COMMENT);
            break;
        }

        if (byte == '"' || byte == '\'') {
            index = syntax_scan_quoted_string(line, index, output_tokens);
            continue;
        }

        bool previous_was_identifier = (index > 0 && is_syntax_identifier_character(line.data[index - 1]));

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
                syntax_highlight_word(syntax, word, word_start, true, output_tokens);
            }

            continue;
        }

        index += 1;
    }

    return state;
}

const Syntax_Definition ini_syntax_definition = {
    .name                 = "INI",
    .extensions           = ini_extensions,
    .extension_count      = (int)(sizeof(ini_extensions) / sizeof(ini_extensions[0])),
    .filenames            = ini_filenames,
    .filename_count       = (int)(sizeof(ini_filenames) / sizeof(ini_filenames[0])),
    .single_line_comment  = ";",
    .highlight_strings    = true,
    .highlight_characters = true,
    .highlight_numbers    = true,
    .keywords             = ini_keywords,
    .keyword_count        = (int)(sizeof(ini_keywords) / sizeof(ini_keywords[0])),
    .highlight_line       = ini_highlight_line,
};

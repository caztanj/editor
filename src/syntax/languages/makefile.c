const char *const makefile_extensions[] = {
    ".mk",
    ".mak",
};

const char *const makefile_filenames[] = {
    "Makefile",
    "makefile",
    "GNUmakefile",
};

const char *const makefile_keywords[] = {
    "define",
    "else",
    "endef",
    "endif",
    "export",
    "ifdef",
    "ifeq",
    "ifndef",
    "ifneq",
    "include",
    "override",
    "private",
    "sinclude",
    "undefine",
    "unexport",
    "vpath",
};

int makefile_scan_variable_reference(String line, int start_index, u8 *output_tokens) {
    int index = start_index + 1;

    if (index >= line.count) {
        return start_index + 1;
    }

    u8 next = line.data[index];

    if (next == '(' || next == '{') {
        u8 close_byte = (next == '(') ? ')' : '}';
        int depth     = 1;

        index += 1;

        while (index < line.count && depth > 0) {
            if (line.data[index] == next) {
                depth += 1;
            } else if (line.data[index] == close_byte) {
                depth -= 1;
            }

            index += 1;
        }

        fill_syntax_tokens(output_tokens, start_index, index - start_index, SYNTAX_TOKEN_PREPROCESSOR);

        return index;
    }

    index += 1;

    fill_syntax_tokens(output_tokens, start_index, index - start_index, SYNTAX_TOKEN_PREPROCESSOR);

    return index;
}

Syntax_Line_State makefile_highlight_line(const Syntax_Definition *syntax, String line, Syntax_Line_State state, u8 *output_tokens) {
    int index = 0;

    if (line.count > 0 && line.data[0] != '\t') {
        while (index < line.count && line.data[index] == ' ') {
            index += 1;
        }

        bool starts_with_keyword = false;

        if (index < line.count && is_syntax_identifier_start(line.data[index])) {
            int first_word_end = index + 1;

            while (first_word_end < line.count && is_syntax_identifier_character(line.data[first_word_end])) {
                first_word_end += 1;
            }

            String first_word = slice(line, index, first_word_end - index);

            starts_with_keyword = syntax_list_contains(syntax->keywords, syntax->keyword_count, first_word);
        }

        if (!starts_with_keyword && index < line.count && line.data[index] != '#') {
            int operator_position = -1;
            int skip_after        = 1;

            for (int scan = index; scan < line.count; scan++) {
                u8 scan_byte = line.data[scan];

                if (scan_byte == '#') break;

                if (scan_byte == '=' || line_matches_at(line, scan, ":=") || line_matches_at(line, scan, "::=") || line_matches_at(line, scan, "?=") || line_matches_at(line, scan, "+=")) {
                    operator_position = scan;

                    if (scan_byte == ':') {
                        skip_after = line_matches_at(line, scan, "::=") ? 3 : 2;
                    } else if (scan_byte == '?' || scan_byte == '+') {
                        skip_after = 2;
                    }

                    break;
                }
                if (scan_byte == ':') {
                    operator_position = scan;
                    skip_after        = 1;

                    break;
                }
            }

            if (operator_position > index) {
                int name_end = operator_position;

                while (name_end > index && (line.data[name_end - 1] == ' ' || line.data[name_end - 1] == '\t')) {
                    name_end -= 1;
                }

                if (name_end > index) {
                    fill_syntax_tokens(output_tokens, index, name_end - index, SYNTAX_TOKEN_TYPE);
                }

                index = operator_position + skip_after;
            }
        }
    }

    while (index < line.count) {
        u8 byte = line.data[index];

        if (byte == '#') {
            fill_syntax_tokens(output_tokens, index, line.count - index, SYNTAX_TOKEN_COMMENT);
            break;
        }

        if (byte == '$') {
            index = makefile_scan_variable_reference(line, index, output_tokens);
            continue;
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
                syntax_highlight_word(syntax, word, word_start, false, output_tokens);
            }

            continue;
        }

        index += 1;
    }

    return state;
}

const Syntax_Definition makefile_syntax_definition = {
    .name                 = "Makefile",
    .extensions           = makefile_extensions,
    .extension_count      = (int)(sizeof(makefile_extensions) / sizeof(makefile_extensions[0])),
    .filenames            = makefile_filenames,
    .filename_count       = (int)(sizeof(makefile_filenames) / sizeof(makefile_filenames[0])),
    .single_line_comment  = "#",
    .highlight_strings    = true,
    .highlight_characters = true,
    .highlight_numbers    = true,
    .keywords             = makefile_keywords,
    .keyword_count        = (int)(sizeof(makefile_keywords) / sizeof(makefile_keywords[0])),
    .highlight_line       = makefile_highlight_line,
};

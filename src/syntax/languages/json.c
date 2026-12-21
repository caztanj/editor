const char *const json_extensions[] = {
    ".json",
    ".jsonc",
};

const char *const json_keywords[] = {
    "false",
    "null",
    "true",
};

Syntax_Line_State json_highlight_line(const Syntax_Definition *syntax, String line, Syntax_Line_State state, u8 *output_tokens) {
    int index = 0;

    while (index < line.count) {
        if (state.kind == SYNTAX_STATE_MULTILINE_COMMENT) {
            if (line_matches_at(line, index, "*/")) {
                fill_syntax_tokens(output_tokens, index, 2, SYNTAX_TOKEN_COMMENT);

                index += 2;

                state.kind = SYNTAX_STATE_NORMAL;
            } else {
                fill_syntax_tokens(output_tokens, index, 1, SYNTAX_TOKEN_COMMENT);
                index += 1;
            }

            continue;
        }

        if (line_matches_at(line, index, "//")) {
            fill_syntax_tokens(output_tokens, index, line.count - index, SYNTAX_TOKEN_COMMENT);
            break;
        }

        if (line_matches_at(line, index, "/*")) {
            fill_syntax_tokens(output_tokens, index, 2, SYNTAX_TOKEN_COMMENT);

            index += 2;

            state.kind = SYNTAX_STATE_MULTILINE_COMMENT;

            continue;
        }

        u8 byte = line.data[index];

        if (byte == '"') {
            int string_start = index;

            index = syntax_scan_quoted_string(line, index, output_tokens);

            int lookahead = index;

            while (lookahead < line.count && (line.data[lookahead] == ' ' || line.data[lookahead] == '\t')) {
                lookahead += 1;
            }

            if (lookahead < line.count && line.data[lookahead] == ':') {
                fill_syntax_tokens(output_tokens, string_start, index - string_start, SYNTAX_TOKEN_TYPE);
            }

            continue;
        }

        bool previous_was_identifier = (index > 0 && is_syntax_identifier_character(line.data[index - 1]));

        if (!previous_was_identifier && byte == '-' && index + 1 < line.count && is_syntax_digit(line.data[index + 1])) {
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

            String word = slice(line, word_start, index - word_start);

            syntax_highlight_word(syntax, word, word_start, false, output_tokens);

            continue;
        }

        index += 1;
    }

    return state;
}

const Syntax_Definition json_syntax_definition = {
    .name                    = "JSON",
    .extensions              = json_extensions,
    .extension_count         = (int)(sizeof(json_extensions) / sizeof(json_extensions[0])),
    .single_line_comment     = "//",
    .multiline_comment_start = "/*",
    .multiline_comment_end   = "*/",
    .highlight_strings       = true,
    .highlight_numbers       = true,
    .keywords                = json_keywords,
    .keyword_count           = (int)(sizeof(json_keywords) / sizeof(json_keywords[0])),
    .highlight_line          = json_highlight_line,
};

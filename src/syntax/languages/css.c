const char *const css_extensions[] = {
    ".css",
    ".scss",
};

const char *const css_keywords[] = {
    "absolute",
    "auto",
    "block",
    "bold",
    "center",
    "fixed",
    "flex",
    "grid",
    "hidden",
    "important",
    "inherit",
    "initial",
    "inline",
    "none",
    "normal",
    "relative",
    "solid",
    "sticky",
    "transparent",
    "unset",
};

bool is_css_identifier_character(u8 byte) {
    return is_syntax_identifier_character(byte) || byte == '-';
}

Syntax_Line_State css_highlight_line(const Syntax_Definition *syntax, String line, Syntax_Line_State state, u8 *output_tokens) {
    int index = 0;

    while (index < line.count) {
        if (state.kind == SYNTAX_STATE_MULTILINE_COMMENT) {
            if (line_matches_at(line, index, "*/")) {
                fill_syntax_tokens(output_tokens, index, 2, SYNTAX_TOKEN_COMMENT);

                index += 2;

                state.kind  = SYNTAX_STATE_NORMAL;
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

            state.kind  = SYNTAX_STATE_MULTILINE_COMMENT;

            continue;
        }

        u8 byte = line.data[index];

        if (byte == '"' || byte == '\'') {
            index = syntax_scan_quoted_string(line, index, output_tokens);
            continue;
        }

        if (byte == '@' && index + 1 < line.count && is_css_identifier_character(line.data[index + 1])) {
            int rule_start = index;

            index += 1;

            while (index < line.count && is_css_identifier_character(line.data[index])) {
                index += 1;
            }

            fill_syntax_tokens(output_tokens, rule_start, index - rule_start, SYNTAX_TOKEN_PREPROCESSOR);

            continue;
        }

        if (byte == '#' && index + 1 < line.count && is_syntax_hex_digit(line.data[index + 1])) {
            int hex_start = index;
            int scan      = index + 1;

            while (scan < line.count && is_syntax_hex_digit(line.data[scan])) {
                scan += 1;
            }

            if (scan >= line.count || !is_css_identifier_character(line.data[scan])) {
                fill_syntax_tokens(output_tokens, hex_start, scan - hex_start, SYNTAX_TOKEN_NUMBER);

                index = scan;

                continue;
            }
        }

        bool previous_was_identifier = (index > 0 && is_css_identifier_character(line.data[index - 1]));

        if (!previous_was_identifier && (is_syntax_digit(byte) || (byte == '.' && index + 1 < line.count && is_syntax_digit(line.data[index + 1])))) {
            int number_start = index;

            index = syntax_scan_number(line, index, output_tokens);

            if (index < line.count && line.data[index] == '%') {
                index += 1;
                fill_syntax_tokens(output_tokens, number_start, index - number_start, SYNTAX_TOKEN_NUMBER);
            }

            continue;
        }

        if (!previous_was_identifier && (is_syntax_identifier_start(byte) || (byte == '-' && index + 1 < line.count && (is_syntax_identifier_start(line.data[index + 1]) || line.data[index + 1] == '-')))) {
            int word_start = index;

            index += 1;

            while (index < line.count && is_css_identifier_character(line.data[index])) {
                index += 1;
            }

            int lookahead = index;

            while (lookahead < line.count && (line.data[lookahead] == ' ' || line.data[lookahead] == '\t')) {
                lookahead += 1;
            }

            bool is_property = (lookahead < line.count && line.data[lookahead] == ':' && (lookahead + 1 >= line.count || line.data[lookahead + 1] != ':'));

            if (is_property) {
                fill_syntax_tokens(output_tokens, word_start, index - word_start, SYNTAX_TOKEN_TYPE);
            } else {
                String word = slice(line, word_start, index - word_start);
                syntax_highlight_word(syntax, word, word_start, false, output_tokens);
            }

            continue;
        }

        index += 1;
    }

    return state;
}

const Syntax_Definition css_syntax_definition = {
    .name                    = "CSS",
    .extensions              = css_extensions,
    .extension_count         = (int)(sizeof(css_extensions) / sizeof(css_extensions[0])),
    .single_line_comment     = "//",
    .multiline_comment_start = "/*",
    .multiline_comment_end   = "*/",
    .highlight_strings       = true,
    .highlight_characters    = true,
    .highlight_numbers       = true,
    .keywords                = css_keywords,
    .keyword_count                   = (int)(sizeof(css_keywords) / sizeof(css_keywords[0])),
    .highlight_line                  = css_highlight_line,
    .disable_single_line_comment_for_css = true,
};

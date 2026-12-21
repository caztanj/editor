const char *const markdown_extensions[] = {
    ".md",
    ".markdown",
    ".mdown",
};

bool is_markdown_horizontal_rule(String line, int start_index) {
    u8 marker = line.data[start_index];

    if (marker != '-' && marker != '*' && marker != '_') {
        return false;
    }

    int count = 0;

    for (int index = start_index; index < line.count; index++) {
        u8 byte = line.data[index];

        if (byte == marker) {
            count += 1;
        } else if (byte != ' ' && byte != '\t') {
            return false;
        }
    }

    return count >= 3;
}

Syntax_Line_State markdown_highlight_line(const Syntax_Definition *syntax, String line, Syntax_Line_State state, u8 *output_tokens) {
    UNUSED(syntax);

    int first_non_space = 0;

    while (first_non_space < line.count && (line.data[first_non_space] == ' ' || line.data[first_non_space] == '\t')) {
        first_non_space += 1;
    }

    if (state.kind == SYNTAX_STATE_MULTILINE_STRING) {
        u8 fence = state.delimiter;

        if (first_non_space + 2 < line.count && line.data[first_non_space] == fence && line.data[first_non_space + 1] == fence && line.data[first_non_space + 2] == fence) {
            fill_syntax_tokens(output_tokens, 0, line.count, SYNTAX_TOKEN_PREPROCESSOR);
            return (Syntax_Line_State) { 0 };
        }

        fill_syntax_tokens(output_tokens, 0, line.count, SYNTAX_TOKEN_STRING);

        return state;
    }

    if (first_non_space + 2 < line.count && ((line.data[first_non_space] == '`' && line.data[first_non_space + 1] == '`' && line.data[first_non_space + 2] == '`') || (line.data[first_non_space] == '~' && line.data[first_non_space + 1] == '~' && line.data[first_non_space + 2] == '~'))) {
        fill_syntax_tokens(output_tokens, 0, line.count, SYNTAX_TOKEN_PREPROCESSOR);

        state.kind      = SYNTAX_STATE_MULTILINE_STRING;
        state.delimiter = line.data[first_non_space];

        return state;
    }

    if (first_non_space < line.count && line.data[first_non_space] == '#') {
        int hash_count = 0;
        int scan       = first_non_space;

        while (scan < line.count && line.data[scan] == '#' && hash_count < 7) {
            hash_count += 1;
            scan       += 1;
        }

        if (hash_count <= 6 && (scan >= line.count || line.data[scan] == ' ' || line.data[scan] == '\t')) {
            fill_syntax_tokens(output_tokens, 0, line.count, SYNTAX_TOKEN_KEYWORD);
            return state;
        }
    }

    if (first_non_space < line.count && (line.data[first_non_space] == '>' || is_markdown_horizontal_rule(line, first_non_space))) {
        fill_syntax_tokens(output_tokens, 0, line.count, SYNTAX_TOKEN_COMMENT);
        return state;
    }

    int index = first_non_space;

    if (index + 1 < line.count && (line.data[index] == '-' || line.data[index] == '*' || line.data[index] == '+') && line.data[index + 1] == ' ') {
        fill_syntax_tokens(output_tokens, index, 1, SYNTAX_TOKEN_PREPROCESSOR);
        index += 2;
    }

    while (index < line.count) {
        u8 byte = line.data[index];

        if (byte == '`') {
            int code_start = index;

            index += 1;

            while (index < line.count && line.data[index] != '`') {
                index += 1;
            }

            if (index < line.count && line.data[index] == '`') {
                index += 1;
            }

            fill_syntax_tokens(output_tokens, code_start, index - code_start, SYNTAX_TOKEN_STRING);

            continue;
        }

        if (line_matches_at(line, index, "**")) {
            int bold_start = index;
            int scan       = index + 2;

            while (scan + 1 < line.count && !line_matches_at(line, scan, "**")) {
                scan += 1;
            }

            if (scan + 1 < line.count && line_matches_at(line, scan, "**")) {
                index = scan + 2;

                fill_syntax_tokens(output_tokens, bold_start, index - bold_start, SYNTAX_TOKEN_KEYWORD);

                continue;
            }
        }

        if (byte == '[') {
            int label_start = index;
            int scan        = index + 1;

            while (scan < line.count && line.data[scan] != ']') {
                scan += 1;
            }

            if (scan < line.count && line.data[scan] == ']' && scan + 1 < line.count && line.data[scan + 1] == '(') {
                int label_end = scan + 1;
                int url_start = label_end;
                int url_scan  = url_start + 1;

                while (url_scan < line.count && line.data[url_scan] != ')') {
                    url_scan += 1;
                }

                if (url_scan < line.count && line.data[url_scan] == ')') {
                    int url_end = url_scan + 1;

                    fill_syntax_tokens(output_tokens, label_start, label_end - label_start, SYNTAX_TOKEN_TYPE);
                    fill_syntax_tokens(output_tokens, url_start, url_end - url_start, SYNTAX_TOKEN_STRING);

                    index = url_end;

                    continue;
                }
            }
        }

        index += 1;
    }

    return state;
}

const Syntax_Definition markdown_syntax_definition = {
    .name            = "Markdown",
    .extensions      = markdown_extensions,
    .extension_count = (int)(sizeof(markdown_extensions) / sizeof(markdown_extensions[0])),
    .highlight_line  = markdown_highlight_line,
};

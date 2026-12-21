const char *const html_extensions[] = {
    ".html",
    ".htm",
    ".xml",
    ".svg",
};

bool is_html_name_character(u8 byte) {
    return is_syntax_identifier_character(byte) || byte == '-' || byte == ':';
}

int html_scan_attribute_string(String line, int start_index, u8 *output_tokens) {
    u8  quote = line.data[start_index];
    int index = start_index + 1;

    while (index < line.count) {
        if (line.data[index] == quote) {
            index += 1;
            break;
        }

        index += 1;
    }

    fill_syntax_tokens(output_tokens, start_index, index - start_index, SYNTAX_TOKEN_STRING);

    return index;
}

Syntax_Line_State html_highlight_line(const Syntax_Definition *syntax, String line, Syntax_Line_State state, u8 *output_tokens) {
    UNUSED(syntax);

    int index = 0;

    while (index < line.count) {
        if (state.kind == SYNTAX_STATE_MULTILINE_COMMENT) {
            if (line_matches_at(line, index, "-->")) {
                fill_syntax_tokens(output_tokens, index, 3, SYNTAX_TOKEN_COMMENT);

                index += 3;

                state.kind = SYNTAX_STATE_NORMAL;
            } else {
                fill_syntax_tokens(output_tokens, index, 1, SYNTAX_TOKEN_COMMENT);
                index += 1;
            }

            continue;
        }

        if (state.kind == SYNTAX_STATE_CUSTOM) {
            u8 byte = line.data[index];

            if (line_matches_at(line, index, "/>")) {
                index += 2;

                state.kind = SYNTAX_STATE_NORMAL;

                continue;
            }

            if (byte == '>') {
                index += 1;

                state.kind = SYNTAX_STATE_NORMAL;

                continue;
            }

            if (byte == '"' || byte == '\'') {
                index = html_scan_attribute_string(line, index, output_tokens);
                continue;
            }

            if (is_syntax_identifier_start(byte)) {
                int attribute_start = index;

                index += 1;

                while (index < line.count && is_html_name_character(line.data[index])) {
                    index += 1;
                }

                fill_syntax_tokens(output_tokens, attribute_start, index - attribute_start, SYNTAX_TOKEN_TYPE);

                continue;
            }

            index += 1;

            continue;
        }

        if (line_matches_at(line, index, "<!--")) {
            fill_syntax_tokens(output_tokens, index, 4, SYNTAX_TOKEN_COMMENT);

            index += 4;

            state.kind = SYNTAX_STATE_MULTILINE_COMMENT;

            continue;
        }

        if (line_matches_at(line, index, "<!")) {
            int declaration_start = index;

            index += 2;

            while (index < line.count && line.data[index] != '>') {
                index += 1;
            }

            if (index < line.count && line.data[index] == '>') {
                index += 1;
            }

            fill_syntax_tokens(output_tokens, declaration_start, index - declaration_start, SYNTAX_TOKEN_PREPROCESSOR);

            continue;
        }

        u8 byte = line.data[index];

        if (byte == '<') {
            int scan = index + 1;

            if (scan < line.count && line.data[scan] == '/') {
                scan += 1;
            }

            if (scan < line.count && is_syntax_identifier_start(line.data[scan])) {
                int tag_start = scan;

                scan += 1;

                while (scan < line.count && is_html_name_character(line.data[scan])) {
                    scan += 1;
                }

                fill_syntax_tokens(output_tokens, tag_start, scan - tag_start, SYNTAX_TOKEN_KEYWORD);

                index      = scan;
                state.kind = SYNTAX_STATE_CUSTOM;

                continue;
            }
        }

        if (byte == '&') {
            int entity_start = index;
            int scan         = index + 1;

            if (scan < line.count && line.data[scan] == '#') {
                scan += 1;
            }

            while (scan < line.count && is_syntax_identifier_character(line.data[scan])) {
                scan += 1;
            }

            if (scan > entity_start + 1 && scan < line.count && line.data[scan] == ';') {
                scan += 1;

                fill_syntax_tokens(output_tokens, entity_start, scan - entity_start, SYNTAX_TOKEN_PREPROCESSOR);

                index = scan;

                continue;
            }
        }

        index += 1;
    }

    return state;
}

const Syntax_Definition html_syntax_definition = {
    .name                    = "HTML",
    .extensions              = html_extensions,
    .extension_count         = (int)(sizeof(html_extensions) / sizeof(html_extensions[0])),
    .multiline_comment_start = "<!--",
    .multiline_comment_end   = "-->",
    .highlight_strings       = true,
    .highlight_characters    = true,
    .highlight_line          = html_highlight_line,
};

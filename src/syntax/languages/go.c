const char *const go_extensions[] = {
    ".go",
};

const char *const go_keywords[] = {
    "break",
    "case",
    "chan",
    "const",
    "continue",
    "default",
    "defer",
    "else",
    "fallthrough",
    "false",
    "for",
    "func",
    "go",
    "goto",
    "if",
    "import",
    "interface",
    "iota",
    "map",
    "nil",
    "package",
    "range",
    "return",
    "select",
    "struct",
    "switch",
    "true",
    "type",
    "var",
};

const char *const go_types[] = {
    "any",
    "bool",
    "byte",
    "comparable",
    "complex128",
    "complex64",
    "error",
    "float32",
    "float64",
    "int",
    "int16",
    "int32",
    "int64",
    "int8",
    "rune",
    "string",
    "uint",
    "uint16",
    "uint32",
    "uint64",
    "uint8",
    "uintptr",
};

Syntax_Line_State go_highlight_line(const Syntax_Definition *syntax, String line, Syntax_Line_State state, u8 *output_tokens) {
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

        if (state.kind == SYNTAX_STATE_MULTILINE_STRING) {
            u8 byte = line.data[index];

            fill_syntax_tokens(output_tokens, index, 1, SYNTAX_TOKEN_STRING);

            index += 1;

            if (byte == '`') {
                state.kind = SYNTAX_STATE_NORMAL;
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

        if (byte == '`') {
            fill_syntax_tokens(output_tokens, index, 1, SYNTAX_TOKEN_STRING);

            index += 1;

            state.kind  = SYNTAX_STATE_MULTILINE_STRING;

            continue;
        }

        if (byte == '"' || byte == '\'') {
            index = syntax_scan_quoted_string(line, index, output_tokens);
            continue;
        }

        bool previous_was_identifier = (index > 0 && is_syntax_identifier_character(line.data[index - 1]));

        if (!previous_was_identifier && (is_syntax_digit(byte) || (byte == '.' && index + 1 < line.count && is_syntax_digit(line.data[index + 1])))) {
            index = syntax_scan_number(line, index, output_tokens);
            continue;
        }

        if (is_syntax_identifier_start(byte)) {
            int word_start = index;

            index += 1;

            while (index < line.count && is_syntax_identifier_character(line.data[index])) {
                index += 1;
            }

            bool is_property_name = (word_start > 0 && line.data[word_start - 1] == '.' && !(word_start >= 2 && line.data[word_start - 2] == '.'));

            if (!is_property_name) {
                String word = slice(line, word_start, index - word_start);

                if (syntax_list_contains(syntax->keywords, syntax->keyword_count, word)) {
                    fill_syntax_tokens(output_tokens, word_start, index - word_start, SYNTAX_TOKEN_KEYWORD);
                } else if (syntax_list_contains(syntax->types, syntax->type_count, word)) {
                    fill_syntax_tokens(output_tokens, word_start, index - word_start, SYNTAX_TOKEN_TYPE);
                }
            }

            continue;
        }

        index += 1;
    }

    return state;
}

const Syntax_Definition go_syntax_definition = {
    .name                    = "Go",
    .extensions              = go_extensions,
    .extension_count         = (int)(sizeof(go_extensions) / sizeof(go_extensions[0])),
    .single_line_comment     = "//",
    .multiline_comment_start = "/*",
    .multiline_comment_end   = "*/",
    .highlight_strings       = true,
    .highlight_characters    = true,
    .highlight_numbers       = true,
    .keywords                = go_keywords,
    .keyword_count           = (int)(sizeof(go_keywords) / sizeof(go_keywords[0])),
    .types                   = go_types,
    .type_count              = (int)(sizeof(go_types) / sizeof(go_types[0])),
    .highlight_line          = go_highlight_line,
};

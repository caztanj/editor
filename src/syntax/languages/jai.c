const char *const jai_extensions[] = {
    ".jai",
};

const char *const jai_keywords[] = {
    "asm",
    "auto_cast",
    "break",
    "case",
    "cast",
    "code_of",
    "context",
    "continue",
    "defer",
    "else",
    "enum",
    "enum_flags",
    "false",
    "for",
    "if",
    "ifx",
    "inline",
    "interface",
    "is_constant",
    "it",
    "it_index",
    "no_inline",
    "null",
    "operator",
    "pop_context",
    "push_context",
    "remove",
    "return",
    "size_of",
    "struct",
    "then",
    "true",
    "type_info",
    "type_of",
    "union",
    "using",
    "while",
    "xx",
};

const char *const jai_types[] = {
    "Any",
    "Code",
    "Type",
    "bool",
    "float",
    "float32",
    "float64",
    "int",
    "s16",
    "s32",
    "s64",
    "s8",
    "string",
    "u16",
    "u32",
    "u64",
    "u8",
    "void",
};

Syntax_Line_State jai_highlight_line(const Syntax_Definition *syntax, String line, Syntax_Line_State state, u8 *output_tokens) {
    int index = 0;

    while (index < line.count) {
        if (state.kind == SYNTAX_STATE_MULTILINE_COMMENT) {
            if (line_matches_at(line, index, "/*")) {
                fill_syntax_tokens(output_tokens, index, 2, SYNTAX_TOKEN_COMMENT);

                index += 2;

                if (state.depth < UINT8_MAX) {
                    state.depth += 1;
                }
            } else if (line_matches_at(line, index, "*/")) {
                fill_syntax_tokens(output_tokens, index, 2, SYNTAX_TOKEN_COMMENT);

                index += 2;

                if (state.depth > 1) {
                    state.depth -= 1;
                } else {
                    state.kind  = SYNTAX_STATE_NORMAL;
                    state.depth = 0;
                }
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
            state.depth = 1;

            continue;
        }

        u8 byte = line.data[index];

        if (byte == '"') {
            index = syntax_scan_quoted_string(line, index, output_tokens);
            continue;
        }

        bool previous_was_identifier = (index > 0 && is_syntax_identifier_character(line.data[index - 1]));

        if (!previous_was_identifier && (byte == '#' || byte == '@') && index + 1 < line.count && is_syntax_identifier_start(line.data[index + 1])) {
            int token_start = index;

            index += 1;

            while (index < line.count && is_syntax_identifier_character(line.data[index])) {
                index += 1;
            }

            fill_syntax_tokens(output_tokens, token_start, index - token_start, SYNTAX_TOKEN_PREPROCESSOR);

            continue;
        }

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

const Syntax_Definition jai_syntax_definition = {
    .name                      = "Jai",
    .extensions                = jai_extensions,
    .extension_count           = (int)(sizeof(jai_extensions) / sizeof(jai_extensions[0])),
    .single_line_comment       = "//",
    .multiline_comment_start   = "/*",
    .multiline_comment_end     = "*/",
    .nested_multiline_comments = true,
    .highlight_strings         = true,
    .highlight_characters      = false,
    .highlight_numbers         = true,
    .keywords                  = jai_keywords,
    .keyword_count             = (int)(sizeof(jai_keywords) / sizeof(jai_keywords[0])),
    .types                     = jai_types,
    .type_count                = (int)(sizeof(jai_types) / sizeof(jai_types[0])),
    .highlight_line            = jai_highlight_line,
};

const char *const odin_extensions[] = {
    ".odin",
};

const char *const odin_keywords[] = {
    "asm",
    "auto_cast",
    "bit_set",
    "break",
    "case",
    "cast",
    "context",
    "continue",
    "defer",
    "distinct",
    "do",
    "dynamic",
    "else",
    "enum",
    "fallthrough",
    "false",
    "for",
    "foreign",
    "if",
    "import",
    "in",
    "map",
    "matrix",
    "nil",
    "not_in",
    "or_break",
    "or_continue",
    "or_else",
    "or_return",
    "package",
    "proc",
    "return",
    "struct",
    "switch",
    "transmute",
    "true",
    "typeid",
    "union",
    "using",
    "when",
    "where",
};

const char *const odin_types[] = {
    "any",
    "b16",
    "b32",
    "b64",
    "b8",
    "bool",
    "byte",
    "complex128",
    "complex32",
    "complex64",
    "cstring",
    "f16",
    "f32",
    "f64",
    "i128",
    "i16",
    "i32",
    "i64",
    "i8",
    "int",
    "quaternion128",
    "quaternion256",
    "quaternion64",
    "rawptr",
    "rune",
    "string",
    "u128",
    "u16",
    "u32",
    "u64",
    "u8",
    "uint",
    "uintptr",
};

Syntax_Line_State odin_highlight_line(const Syntax_Definition *syntax, String line, Syntax_Line_State state, u8 *output_tokens) {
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
            state.depth = 1;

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

        if (!previous_was_identifier && (byte == '#' || byte == '@') && index + 1 < line.count && is_syntax_identifier_start(line.data[index + 1])) {
            int directive_start = index;

            index += 1;

            while (index < line.count && is_syntax_identifier_character(line.data[index])) {
                index += 1;
            }

            fill_syntax_tokens(output_tokens, directive_start, index - directive_start, SYNTAX_TOKEN_PREPROCESSOR);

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
                syntax_highlight_word(syntax, word, word_start, false, output_tokens);
            }

            continue;
        }

        index += 1;
    }

    return state;
}

const Syntax_Definition odin_syntax_definition = {
    .name                      = "Odin",
    .extensions                = odin_extensions,
    .extension_count           = (int)(sizeof(odin_extensions) / sizeof(odin_extensions[0])),
    .single_line_comment       = "//",
    .multiline_comment_start   = "/*",
    .multiline_comment_end     = "*/",
    .nested_multiline_comments = true,
    .highlight_strings         = true,
    .highlight_characters      = true,
    .highlight_numbers         = true,
    .keywords                  = odin_keywords,
    .keyword_count             = (int)(sizeof(odin_keywords) / sizeof(odin_keywords[0])),
    .types                     = odin_types,
    .type_count                = (int)(sizeof(odin_types) / sizeof(odin_types[0])),
    .highlight_line            = odin_highlight_line,
};

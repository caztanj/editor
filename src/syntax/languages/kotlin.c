const char *const kotlin_extensions[] = {
    ".kt",
    ".kts",
};

const char *const kotlin_keywords[] = {
    "abstract",
    "actual",
    "annotation",
    "as",
    "break",
    "by",
    "catch",
    "class",
    "companion",
    "const",
    "constructor",
    "continue",
    "crossinline",
    "data",
    "do",
    "else",
    "enum",
    "expect",
    "external",
    "false",
    "final",
    "finally",
    "for",
    "fun",
    "get",
    "if",
    "import",
    "in",
    "infix",
    "init",
    "inline",
    "inner",
    "interface",
    "internal",
    "is",
    "lateinit",
    "noinline",
    "null",
    "object",
    "open",
    "operator",
    "out",
    "override",
    "package",
    "private",
    "protected",
    "public",
    "reified",
    "return",
    "sealed",
    "set",
    "super",
    "suspend",
    "tailrec",
    "this",
    "throw",
    "true",
    "try",
    "typealias",
    "typeof",
    "val",
    "var",
    "vararg",
    "when",
    "where",
    "while",
};

const char *const kotlin_types[] = {
    "Any",
    "Array",
    "Boolean",
    "Byte",
    "Char",
    "Double",
    "Float",
    "Int",
    "List",
    "Long",
    "Map",
    "MutableList",
    "MutableMap",
    "MutableSet",
    "Nothing",
    "Pair",
    "Result",
    "Sequence",
    "Set",
    "Short",
    "String",
    "Triple",
    "UByte",
    "UInt",
    "ULong",
    "UShort",
    "Unit",
};

Syntax_Line_State kotlin_highlight_line(const Syntax_Definition *syntax, String line, Syntax_Line_State state, u8 *output_tokens) {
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
            if (line_matches_at(line, index, "\"\"\"")) {
                fill_syntax_tokens(output_tokens, index, 3, SYNTAX_TOKEN_STRING);

                index += 3;

                state.kind  = SYNTAX_STATE_NORMAL;
            } else {
                fill_syntax_tokens(output_tokens, index, 1, SYNTAX_TOKEN_STRING);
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

        if (line_matches_at(line, index, "\"\"\"")) {
            fill_syntax_tokens(output_tokens, index, 3, SYNTAX_TOKEN_STRING);

            index += 3;

            state.kind = SYNTAX_STATE_MULTILINE_STRING;

            continue;
        }

        u8 byte = line.data[index];

        if (byte == '"' || byte == '\'') {
            index = syntax_scan_quoted_string(line, index, output_tokens);
            continue;
        }

        bool previous_was_identifier = (index > 0 && is_syntax_identifier_character(line.data[index - 1]));

        if (!previous_was_identifier && byte == '@' && index + 1 < line.count && is_syntax_identifier_start(line.data[index + 1])) {
            int annotation_start = index;

            index += 1;

            while (index < line.count && is_syntax_identifier_character(line.data[index])) {
                index += 1;
            }

            fill_syntax_tokens(output_tokens, annotation_start, index - annotation_start, SYNTAX_TOKEN_PREPROCESSOR);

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

const Syntax_Definition kotlin_syntax_definition = {
    .name                      = "Kotlin",
    .extensions                = kotlin_extensions,
    .extension_count           = (int)(sizeof(kotlin_extensions) / sizeof(kotlin_extensions[0])),
    .single_line_comment       = "//",
    .multiline_comment_start   = "/*",
    .multiline_comment_end     = "*/",
    .nested_multiline_comments = true,
    .highlight_strings         = true,
    .highlight_characters      = true,
    .highlight_numbers         = true,
    .keywords                  = kotlin_keywords,
    .keyword_count             = (int)(sizeof(kotlin_keywords) / sizeof(kotlin_keywords[0])),
    .types                     = kotlin_types,
    .type_count                = (int)(sizeof(kotlin_types) / sizeof(kotlin_types[0])),
    .highlight_line            = kotlin_highlight_line,
};

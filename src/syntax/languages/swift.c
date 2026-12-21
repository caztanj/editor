const char *const swift_extensions[] = {
    ".swift",
};

const char *const swift_interpreters[] = {
    "swift",
};

const char *const swift_keywords[] = {
    "Self",
    "actor",
    "as",
    "associatedtype",
    "async",
    "await",
    "borrowing",
    "break",
    "case",
    "catch",
    "class",
    "consuming",
    "continue",
    "default",
    "defer",
    "deinit",
    "didSet",
    "do",
    "else",
    "enum",
    "extension",
    "fallthrough",
    "false",
    "fileprivate",
    "for",
    "func",
    "get",
    "guard",
    "if",
    "import",
    "in",
    "indirect",
    "infix",
    "init",
    "inout",
    "internal",
    "is",
    "isolated",
    "lazy",
    "let",
    "mutating",
    "nil",
    "nonisolated",
    "nonmutating",
    "open",
    "operator",
    "optional",
    "override",
    "package",
    "postfix",
    "precedencegroup",
    "prefix",
    "private",
    "protocol",
    "public",
    "repeat",
    "required",
    "rethrows",
    "return",
    "self",
    "set",
    "some",
    "static",
    "struct",
    "subscript",
    "super",
    "switch",
    "throw",
    "throws",
    "true",
    "try",
    "typealias",
    "unowned",
    "var",
    "weak",
    "where",
    "while",
    "willSet",
};

const char *const swift_types[] = {
    "Any",
    "AnyHashable",
    "AnyObject",
    "Array",
    "Bool",
    "Character",
    "Data",
    "Date",
    "Dictionary",
    "Double",
    "Error",
    "Float",
    "Float16",
    "Float32",
    "Float64",
    "Int",
    "Int16",
    "Int32",
    "Int64",
    "Int8",
    "Never",
    "Optional",
    "Range",
    "Result",
    "Set",
    "StaticString",
    "String",
    "Substring",
    "Task",
    "UInt",
    "UInt16",
    "UInt32",
    "UInt64",
    "UInt8",
    "URL",
    "UUID",
    "Void",
};

Syntax_Line_State swift_highlight_line(const Syntax_Definition *syntax, String line, Syntax_Line_State state, u8 *output_tokens) {
    if (state.kind == SYNTAX_STATE_NORMAL && line.count >= 2 && line.data[0] == '#' && line.data[1] == '!') {
        fill_syntax_tokens(output_tokens, 0, line.count, SYNTAX_TOKEN_COMMENT);
        return state;
    }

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
            if (line.data[index] == '\\') {
                int step = (index + 1 < line.count) ? 2 : 1;

                fill_syntax_tokens(output_tokens, index, step, SYNTAX_TOKEN_STRING);

                index += step;
            } else if (line_matches_at(line, index, "\"\"\"")) {
                fill_syntax_tokens(output_tokens, index, 3, SYNTAX_TOKEN_STRING);

                index += 3;

                state.kind = SYNTAX_STATE_NORMAL;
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

            state.kind  = SYNTAX_STATE_MULTILINE_STRING;

            continue;
        }

        u8 byte = line.data[index];

        if (byte == '"') {
            index = syntax_scan_quoted_string(line, index, output_tokens);
            continue;
        }

        if (byte == '`') {
            index += 1;

            while (index < line.count && line.data[index] != '`') {
                index += 1;
            }

            if (index < line.count && line.data[index] == '`') {
                index += 1;
            }

            continue;
        }

        bool previous_was_identifier = (index > 0 && is_syntax_identifier_character(line.data[index - 1]));

        if (!previous_was_identifier && (byte == '@' || byte == '#') && index + 1 < line.count && is_syntax_identifier_start(line.data[index + 1])) {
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
                syntax_highlight_word(syntax, word, word_start, false, output_tokens);
            }

            continue;
        }

        index += 1;
    }

    return state;
}

const Syntax_Definition swift_syntax_definition = {
    .name                      = "Swift",
    .extensions                = swift_extensions,
    .extension_count           = (int)(sizeof(swift_extensions) / sizeof(swift_extensions[0])),
    .interpreters              = swift_interpreters,
    .interpreter_count         = (int)(sizeof(swift_interpreters) / sizeof(swift_interpreters[0])),
    .single_line_comment       = "//",
    .multiline_comment_start   = "/*",
    .multiline_comment_end     = "*/",
    .nested_multiline_comments = true,
    .highlight_strings         = true,
    .highlight_characters      = false,
    .highlight_numbers         = true,
    .keywords                  = swift_keywords,
    .keyword_count             = (int)(sizeof(swift_keywords) / sizeof(swift_keywords[0])),
    .types                     = swift_types,
    .type_count                = (int)(sizeof(swift_types) / sizeof(swift_types[0])),
    .highlight_line            = swift_highlight_line,
};

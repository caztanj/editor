const char *const javascript_extensions[] = {
    ".js",
    ".mjs",
    ".cjs",
    ".jsx",
};

const char *const javascript_interpreters[] = {
    "node",
    "nodejs",
    "deno",
    "bun",
};

const char *const javascript_keywords[] = {
    "Infinity",
    "NaN",
    "as",
    "async",
    "await",
    "break",
    "case",
    "catch",
    "class",
    "const",
    "continue",
    "debugger",
    "default",
    "delete",
    "do",
    "else",
    "export",
    "extends",
    "false",
    "finally",
    "for",
    "from",
    "function",
    "get",
    "if",
    "import",
    "in",
    "instanceof",
    "let",
    "new",
    "null",
    "of",
    "return",
    "set",
    "static",
    "super",
    "switch",
    "this",
    "throw",
    "true",
    "try",
    "typeof",
    "undefined",
    "var",
    "void",
    "while",
    "with",
    "yield",
};

const char *const javascript_types[] = {
    "Array",
    "ArrayBuffer",
    "BigInt",
    "Boolean",
    "DataView",
    "Date",
    "Error",
    "Float32Array",
    "Float64Array",
    "Function",
    "Int16Array",
    "Int32Array",
    "Int8Array",
    "JSON",
    "Map",
    "Math",
    "Number",
    "Object",
    "Promise",
    "Proxy",
    "RangeError",
    "Reflect",
    "RegExp",
    "Set",
    "String",
    "Symbol",
    "SyntaxError",
    "TypeError",
    "Uint16Array",
    "Uint32Array",
    "Uint8Array",
    "WeakMap",
    "WeakSet",
};

bool is_javascript_identifier_start(u8 byte) {
    return is_syntax_identifier_start(byte) || byte == '$';
}

bool is_javascript_identifier_character(u8 byte) {
    return is_syntax_identifier_character(byte) || byte == '$';
}

Syntax_Line_State javascript_highlight_line(const Syntax_Definition *syntax, String line, Syntax_Line_State state, u8 *output_tokens) {
    if (state.kind == SYNTAX_STATE_NORMAL && state.flags == 0 && line.count >= 2 && line.data[0] == '#' && line.data[1] == '!') {
        fill_syntax_tokens(output_tokens, 0, line.count, SYNTAX_TOKEN_COMMENT);
        return state;
    }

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

        if (state.kind == SYNTAX_STATE_MULTILINE_STRING) {
            u8 byte = line.data[index];

            if (byte == '\\') {
                int step = (index + 1 < line.count) ? 2 : 1;

                fill_syntax_tokens(output_tokens, index, step, SYNTAX_TOKEN_STRING);

                index += step;
            } else if (byte == '`') {
                fill_syntax_tokens(output_tokens, index, 1, SYNTAX_TOKEN_STRING);

                index += 1;

                state.kind = SYNTAX_STATE_NORMAL;
            } else if (line_matches_at(line, index, "${")) {
                index += 2;

                state.kind  = SYNTAX_STATE_NORMAL;

                if (state.flags < UINT8_MAX) {
                    state.flags += 1;
                }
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

            continue;
        }

        u8 byte = line.data[index];

        if (byte == '`') {
            fill_syntax_tokens(output_tokens, index, 1, SYNTAX_TOKEN_STRING);

            index += 1;

            state.kind  = SYNTAX_STATE_MULTILINE_STRING;

            continue;
        }

        if (state.flags > 0 && byte == '{') {
            if (state.depth < UINT8_MAX) {
                state.depth += 1;
            }

            index += 1;

            continue;
        }

        if (state.flags > 0 && byte == '}') {
            if (state.depth > 0) {
                state.depth -= 1;
            } else {
                state.flags -= 1;
                state.kind   = SYNTAX_STATE_MULTILINE_STRING;
            }

            index += 1;

            continue;
        }

        if (byte == '"' || byte == '\'') {
            index = syntax_scan_quoted_string(line, index, output_tokens);
            continue;
        }

        bool previous_was_identifier = (index > 0 && is_javascript_identifier_character(line.data[index - 1]));

        if (!previous_was_identifier && byte == '@' && index + 1 < line.count && is_javascript_identifier_start(line.data[index + 1])) {
            int decorator_start = index;

            index += 1;

            while (index < line.count && is_javascript_identifier_character(line.data[index])) {
                index += 1;
            }

            fill_syntax_tokens(output_tokens, decorator_start, index - decorator_start, SYNTAX_TOKEN_PREPROCESSOR);

            continue;
        }

        if (!previous_was_identifier && (is_syntax_digit(byte) || (byte == '.' && index + 1 < line.count && is_syntax_digit(line.data[index + 1])))) {
            index = syntax_scan_number(line, index, output_tokens);
            continue;
        }

        if (is_javascript_identifier_start(byte)) {
            int word_start = index;

            index += 1;

            while (index < line.count && is_javascript_identifier_character(line.data[index])) {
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

const Syntax_Definition javascript_syntax_definition = {
    .name                    = "JavaScript",
    .extensions              = javascript_extensions,
    .extension_count         = (int)(sizeof(javascript_extensions) / sizeof(javascript_extensions[0])),
    .interpreters            = javascript_interpreters,
    .interpreter_count       = (int)(sizeof(javascript_interpreters) / sizeof(javascript_interpreters[0])),
    .single_line_comment     = "//",
    .multiline_comment_start = "/*",
    .multiline_comment_end   = "*/",
    .highlight_strings       = true,
    .highlight_characters    = true,
    .highlight_numbers       = true,
    .keywords                = javascript_keywords,
    .keyword_count           = (int)(sizeof(javascript_keywords) / sizeof(javascript_keywords[0])),
    .types                   = javascript_types,
    .type_count              = (int)(sizeof(javascript_types) / sizeof(javascript_types[0])),
    .highlight_line          = javascript_highlight_line,
};

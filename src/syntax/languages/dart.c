const char *const dart_extensions[] = {
    ".dart",
};

const char *const dart_keywords[] = {
    "abstract",
    "as",
    "assert",
    "async",
    "await",
    "base",
    "break",
    "case",
    "catch",
    "class",
    "const",
    "continue",
    "covariant",
    "default",
    "deferred",
    "do",
    "else",
    "enum",
    "export",
    "extends",
    "extension",
    "external",
    "factory",
    "false",
    "final",
    "finally",
    "for",
    "get",
    "hide",
    "if",
    "implements",
    "import",
    "in",
    "interface",
    "is",
    "late",
    "library",
    "mixin",
    "new",
    "null",
    "on",
    "operator",
    "part",
    "required",
    "rethrow",
    "return",
    "sealed",
    "set",
    "show",
    "static",
    "super",
    "switch",
    "sync",
    "this",
    "throw",
    "true",
    "try",
    "typedef",
    "var",
    "when",
    "while",
    "with",
    "yield",
};

const char *const dart_types[] = {
    "Duration",
    "Future",
    "Iterable",
    "List",
    "Map",
    "Never",
    "Null",
    "Object",
    "RegExp",
    "Set",
    "Stream",
    "String",
    "Symbol",
    "Type",
    "Uri",
    "bool",
    "double",
    "dynamic",
    "int",
    "num",
    "void",
};

int dart_scan_raw_quoted_string(String line, int start_index, u8 *output_tokens) {
    u8 quote  = line.data[start_index + 1];
    int index = start_index + 2;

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

Syntax_Line_State dart_highlight_line(const Syntax_Definition *syntax, String line, Syntax_Line_State state, u8 *output_tokens) {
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
            const char *closing = (state.delimiter == '"') ? "\"\"\"" : "'''";

            if (line.data[index] == '\\') {
                int step = (index + 1 < line.count) ? 2 : 1;

                fill_syntax_tokens(output_tokens, index, step, SYNTAX_TOKEN_STRING);

                index += step;
            } else if (line_matches_at(line, index, closing)) {
                fill_syntax_tokens(output_tokens, index, 3, SYNTAX_TOKEN_STRING);

                index += 3;

                state.kind       = SYNTAX_STATE_NORMAL;
                state.delimiter  = 0;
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

        if (line_matches_at(line, index, "\"\"\"")) {
            fill_syntax_tokens(output_tokens, index, 3, SYNTAX_TOKEN_STRING);

            index += 3;

            state.kind       = SYNTAX_STATE_MULTILINE_STRING;
            state.delimiter  = '"';

            continue;
        }

        if (line_matches_at(line, index, "'''")) {
            fill_syntax_tokens(output_tokens, index, 3, SYNTAX_TOKEN_STRING);

            index += 3;

            state.kind       = SYNTAX_STATE_MULTILINE_STRING;
            state.delimiter  = '\'';

            continue;
        }

        u8   byte                    = line.data[index];
        bool previous_was_identifier = (index > 0 && is_syntax_identifier_character(line.data[index - 1]));

        if (!previous_was_identifier && byte == 'r' && index + 1 < line.count && (line.data[index + 1] == '"' || line.data[index + 1] == '\'')) {
            index = dart_scan_raw_quoted_string(line, index, output_tokens);
            continue;
        }

        if (byte == '"' || byte == '\'') {
            index = syntax_scan_quoted_string(line, index, output_tokens);
            continue;
        }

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

const Syntax_Definition dart_syntax_definition = {
    .name                    = "Dart",
    .extensions              = dart_extensions,
    .extension_count         = (int)(sizeof(dart_extensions) / sizeof(dart_extensions[0])),
    .single_line_comment     = "//",
    .multiline_comment_start = "/*",
    .multiline_comment_end   = "*/",
    .highlight_strings       = true,
    .highlight_characters    = true,
    .highlight_numbers       = true,
    .keywords                = dart_keywords,
    .keyword_count           = (int)(sizeof(dart_keywords) / sizeof(dart_keywords[0])),
    .types                   = dart_types,
    .type_count              = (int)(sizeof(dart_types) / sizeof(dart_types[0])),
    .highlight_line          = dart_highlight_line,
};

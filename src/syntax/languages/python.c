const char *const python_extensions[] = {
    ".py",
    ".pyi",
    ".pyw",
};

const char *const python_interpreters[] = {
    "python",
    "python3",
    "pypy3",
};

const char *const python_keywords[] = {
    "False",
    "None",
    "True",
    "and",
    "as",
    "assert",
    "async",
    "await",
    "break",
    "case",
    "class",
    "continue",
    "def",
    "del",
    "elif",
    "else",
    "except",
    "finally",
    "for",
    "from",
    "global",
    "if",
    "import",
    "in",
    "is",
    "lambda",
    "match",
    "nonlocal",
    "not",
    "or",
    "pass",
    "raise",
    "return",
    "try",
    "while",
    "with",
    "yield",
};

const char *const python_types[] = {
    "Any",
    "Callable",
    "Dict",
    "List",
    "Optional",
    "Sequence",
    "Set",
    "Tuple",
    "Union",
    "bool",
    "bytearray",
    "bytes",
    "complex",
    "dict",
    "float",
    "frozenset",
    "int",
    "list",
    "object",
    "range",
    "self",
    "set",
    "str",
    "tuple",
    "type",
};

bool is_python_string_prefix_character(u8 byte) {
    char lowered = ascii_to_lower((char)byte);
    return lowered == 'r' || lowered == 'f' || lowered == 'b' || lowered == 'u';
}

int python_match_string_prefix(String line, int index) {
    if (index + 1 < line.count && is_python_string_prefix_character(line.data[index]) && (line.data[index + 1] == '"' || line.data[index + 1] == '\'')) {
        return 1;
    }

    if (index + 2 < line.count && is_python_string_prefix_character(line.data[index]) && is_python_string_prefix_character(line.data[index + 1]) && (line.data[index + 2] == '"' || line.data[index + 2] == '\'')) {
        return 2;
    }

    return 0;
}

Syntax_Line_State python_highlight_line(const Syntax_Definition *syntax, String line, Syntax_Line_State state, u8 *output_tokens) {
    int index = 0;

    while (index < line.count) {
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

        u8 byte = line.data[index];

        if (byte == '#') {
            fill_syntax_tokens(output_tokens, index, line.count - index, SYNTAX_TOKEN_COMMENT);
            break;
        }

        bool previous_was_identifier = (index > 0 && is_syntax_identifier_character(line.data[index - 1]));

        int prefix_length = !previous_was_identifier ? python_match_string_prefix(line, index) : 0;

        if (prefix_length > 0) {
            int quote_index = index + prefix_length;
            u8 quote        = line.data[quote_index];

            if ((quote == '"' && line_matches_at(line, quote_index, "\"\"\"")) || (quote == '\'' && line_matches_at(line, quote_index, "'''"))) {
                fill_syntax_tokens(output_tokens, index, prefix_length + 3, SYNTAX_TOKEN_STRING);

                index = quote_index + 3;

                state.kind      = SYNTAX_STATE_MULTILINE_STRING;
                state.delimiter = quote;

                continue;
            }

            int string_start = index;

            index = syntax_scan_quoted_string(line, quote_index, output_tokens);

            fill_syntax_tokens(output_tokens, string_start, prefix_length, SYNTAX_TOKEN_STRING);

            continue;
        }

        if (line_matches_at(line, index, "\"\"\"")) {
            fill_syntax_tokens(output_tokens, index, 3, SYNTAX_TOKEN_STRING);

            index += 3;

            state.kind      = SYNTAX_STATE_MULTILINE_STRING;
            state.delimiter = '"';

            continue;
        }

        if (line_matches_at(line, index, "'''")) {
            fill_syntax_tokens(output_tokens, index, 3, SYNTAX_TOKEN_STRING);

            index += 3;

            state.kind      = SYNTAX_STATE_MULTILINE_STRING;
            state.delimiter = '\'';

            continue;
        }

        if (byte == '"' || byte == '\'') {
            index = syntax_scan_quoted_string(line, index, output_tokens);
            continue;
        }

        if (!previous_was_identifier && byte == '@' && index + 1 < line.count && is_syntax_identifier_start(line.data[index + 1])) {
            int decorator_start = index;

            index += 1;

            while (index < line.count && (is_syntax_identifier_character(line.data[index]) || line.data[index] == '.')) {
                index += 1;
            }

            fill_syntax_tokens(output_tokens, decorator_start, index - decorator_start, SYNTAX_TOKEN_PREPROCESSOR);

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

            bool is_property_name = (word_start > 0 && line.data[word_start - 1] == '.');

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

const Syntax_Definition python_syntax_definition = {
    .name                 = "Python",
    .extensions           = python_extensions,
    .extension_count      = (int)(sizeof(python_extensions) / sizeof(python_extensions[0])),
    .interpreters         = python_interpreters,
    .interpreter_count    = (int)(sizeof(python_interpreters) / sizeof(python_interpreters[0])),
    .single_line_comment  = "#",
    .highlight_strings    = true,
    .highlight_characters = true,
    .highlight_numbers    = true,
    .keywords             = python_keywords,
    .keyword_count        = (int)(sizeof(python_keywords) / sizeof(python_keywords[0])),
    .types                = python_types,
    .type_count           = (int)(sizeof(python_types) / sizeof(python_types[0])),
    .highlight_line       = python_highlight_line,
};

const char *const csharp_extensions[] = {
    ".cs",
};

const char *const csharp_keywords[] = {
    "abstract",
    "as",
    "async",
    "await",
    "base",
    "break",
    "case",
    "catch",
    "checked",
    "class",
    "const",
    "continue",
    "default",
    "delegate",
    "do",
    "else",
    "enum",
    "event",
    "explicit",
    "extern",
    "false",
    "finally",
    "fixed",
    "for",
    "foreach",
    "goto",
    "if",
    "implicit",
    "in",
    "interface",
    "internal",
    "is",
    "lock",
    "namespace",
    "new",
    "null",
    "operator",
    "out",
    "override",
    "params",
    "private",
    "protected",
    "public",
    "readonly",
    "record",
    "ref",
    "required",
    "return",
    "sealed",
    "sizeof",
    "stackalloc",
    "static",
    "struct",
    "switch",
    "this",
    "throw",
    "true",
    "try",
    "typeof",
    "unchecked",
    "unsafe",
    "using",
    "var",
    "virtual",
    "volatile",
    "when",
    "where",
    "while",
    "yield",
};

const char *const csharp_types[] = {
    "Action",
    "DateTime",
    "Dictionary",
    "Func",
    "Guid",
    "IEnumerable",
    "List",
    "String",
    "Task",
    "bool",
    "byte",
    "char",
    "decimal",
    "double",
    "dynamic",
    "float",
    "int",
    "long",
    "nint",
    "nuint",
    "object",
    "sbyte",
    "short",
    "string",
    "uint",
    "ulong",
    "ushort",
    "void",
};

Syntax_Line_State csharp_highlight_line(const Syntax_Definition *syntax, String line, Syntax_Line_State state, u8 *output_tokens) {
    int index = 0;

    if (state.kind == SYNTAX_STATE_NORMAL) {
        int first_non_space = 0;

        while (first_non_space < line.count && (line.data[first_non_space] == ' ' || line.data[first_non_space] == '\t')) {
            first_non_space += 1;
        }

        if (first_non_space < line.count && line.data[first_non_space] == '#') {
            int directive_start = first_non_space;
            int directive_end   = directive_start + 1;

            while (directive_end < line.count && (line.data[directive_end] == ' ' || line.data[directive_end] == '\t')) {
                directive_end += 1;
            }

            while (directive_end < line.count && is_syntax_identifier_character(line.data[directive_end])) {
                directive_end += 1;
            }

            fill_syntax_tokens(output_tokens, directive_start, directive_end - directive_start, SYNTAX_TOKEN_PREPROCESSOR);

            index = directive_end;
        }
    }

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
            if (state.delimiter == '@') {
                if (line_matches_at(line, index, "\"\"")) {
                    fill_syntax_tokens(output_tokens, index, 2, SYNTAX_TOKEN_STRING);
                    index += 2;
                } else if (line.data[index] == '"') {
                    fill_syntax_tokens(output_tokens, index, 1, SYNTAX_TOKEN_STRING);

                    index += 1;

                    state.kind = SYNTAX_STATE_NORMAL;
                    state.delimiter  = 0;
                } else {
                    fill_syntax_tokens(output_tokens, index, 1, SYNTAX_TOKEN_STRING);
                    index += 1;
                }
            } else if (line_matches_at(line, index, "\"\"\"")) {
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

            continue;
        }

        if (line_matches_at(line, index, "\"\"\"")) {
            fill_syntax_tokens(output_tokens, index, 3, SYNTAX_TOKEN_STRING);

            index += 3;

            state.kind       = SYNTAX_STATE_MULTILINE_STRING;
            state.delimiter  = '"';

            continue;
        }

        if (line_matches_at(line, index, "@\"")) {
            fill_syntax_tokens(output_tokens, index, 2, SYNTAX_TOKEN_STRING);

            index += 2;

            state.kind       = SYNTAX_STATE_MULTILINE_STRING;
            state.delimiter  = '@';

            continue;
        }

        u8 byte = line.data[index];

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

const Syntax_Definition csharp_syntax_definition = {
    .name                    = "C#",
    .extensions              = csharp_extensions,
    .extension_count         = (int)(sizeof(csharp_extensions) / sizeof(csharp_extensions[0])),
    .single_line_comment     = "//",
    .multiline_comment_start = "/*",
    .multiline_comment_end   = "*/",
    .preprocessor_prefix     = '#',
    .highlight_strings       = true,
    .highlight_characters    = true,
    .highlight_numbers       = true,
    .keywords                = csharp_keywords,
    .keyword_count           = (int)(sizeof(csharp_keywords) / sizeof(csharp_keywords[0])),
    .types                   = csharp_types,
    .type_count              = (int)(sizeof(csharp_types) / sizeof(csharp_types[0])),
    .highlight_line          = csharp_highlight_line,
};

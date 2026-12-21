const char *const php_extensions[] = {
    ".php",
    ".phtml",
};

const char *const php_interpreters[] = {
    "php",
};

const char *const php_keywords[] = {
    "abstract",
    "and",
    "as",
    "break",
    "case",
    "catch",
    "class",
    "clone",
    "const",
    "continue",
    "declare",
    "default",
    "do",
    "echo",
    "else",
    "elseif",
    "empty",
    "enum",
    "extends",
    "false",
    "final",
    "finally",
    "fn",
    "for",
    "foreach",
    "function",
    "global",
    "goto",
    "if",
    "implements",
    "include",
    "include_once",
    "instanceof",
    "interface",
    "isset",
    "list",
    "match",
    "namespace",
    "new",
    "null",
    "or",
    "print",
    "private",
    "protected",
    "public",
    "readonly",
    "require",
    "require_once",
    "return",
    "self",
    "static",
    "switch",
    "throw",
    "trait",
    "true",
    "try",
    "unset",
    "use",
    "var",
    "while",
    "xor",
    "yield",
};

const char *const php_types[] = {
    "array",
    "bool",
    "callable",
    "float",
    "int",
    "iterable",
    "mixed",
    "never",
    "object",
    "string",
    "void",
};

Syntax_Line_State php_highlight_line(const Syntax_Definition *syntax, String line, Syntax_Line_State state, u8 *output_tokens) {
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

        if (line_matches_at(line, index, "<?php")) {
            fill_syntax_tokens(output_tokens, index, 5, SYNTAX_TOKEN_PREPROCESSOR);

            index += 5;

            continue;
        }

        if (line_matches_at(line, index, "<?=")) {
            fill_syntax_tokens(output_tokens, index, 3, SYNTAX_TOKEN_PREPROCESSOR);

            index += 3;

            continue;
        }

        if (line_matches_at(line, index, "?>")) {
            fill_syntax_tokens(output_tokens, index, 2, SYNTAX_TOKEN_PREPROCESSOR);

            index += 2;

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

        if (byte == '#') {
            fill_syntax_tokens(output_tokens, index, line.count - index, SYNTAX_TOKEN_COMMENT);
            break;
        }

        if (byte == '"' || byte == '\'') {
            index = syntax_scan_quoted_string(line, index, output_tokens);
            continue;
        }

        if (byte == '$' && index + 1 < line.count && is_syntax_identifier_start(line.data[index + 1])) {
            int variable_start = index;

            index += 1;

            while (index < line.count && is_syntax_identifier_character(line.data[index])) {
                index += 1;
            }

            fill_syntax_tokens(output_tokens, variable_start, index - variable_start, SYNTAX_TOKEN_PREPROCESSOR);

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

            bool preceded_by_arrow = (word_start >= 2 && line_matches_at(line, word_start - 2, "->"));

            if (!preceded_by_arrow) {
                String word = slice(line, word_start, index - word_start);
                syntax_highlight_word(syntax, word, word_start, true, output_tokens);
            }

            continue;
        }

        index += 1;
    }

    return state;
}

const Syntax_Definition php_syntax_definition = {
    .name                    = "PHP",
    .extensions              = php_extensions,
    .extension_count         = (int)(sizeof(php_extensions) / sizeof(php_extensions[0])),
    .interpreters            = php_interpreters,
    .interpreter_count       = (int)(sizeof(php_interpreters) / sizeof(php_interpreters[0])),
    .single_line_comment     = "//",
    .multiline_comment_start = "/*",
    .multiline_comment_end   = "*/",
    .highlight_strings       = true,
    .highlight_characters    = true,
    .highlight_numbers       = true,
    .keywords                = php_keywords,
    .keyword_count           = (int)(sizeof(php_keywords) / sizeof(php_keywords[0])),
    .types                   = php_types,
    .type_count              = (int)(sizeof(php_types) / sizeof(php_types[0])),
    .highlight_line          = php_highlight_line,
};

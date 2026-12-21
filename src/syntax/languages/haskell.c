const char *const haskell_extensions[] = {
    ".hs",
    ".lhs",
};

const char *const haskell_keywords[] = {
    "as",
    "case",
    "class",
    "data",
    "default",
    "deriving",
    "do",
    "else",
    "forall",
    "foreign",
    "hiding",
    "if",
    "import",
    "in",
    "infix",
    "infixl",
    "infixr",
    "instance",
    "let",
    "mdo",
    "module",
    "newtype",
    "of",
    "proc",
    "qualified",
    "rec",
    "then",
    "type",
    "where",
};

const char *const haskell_types[] = {
    "Bool",
    "Char",
    "Double",
    "Either",
    "Eq",
    "False",
    "Float",
    "Foldable",
    "Functor",
    "IO",
    "Int",
    "Integer",
    "Just",
    "Maybe",
    "Monad",
    "Nothing",
    "Num",
    "Ord",
    "Ordering",
    "Read",
    "Show",
    "String",
    "Traversable",
    "True",
    "Word",
};

Syntax_Line_State haskell_highlight_line(const Syntax_Definition *syntax, String line, Syntax_Line_State state, u8 *output_tokens) {
    int index = 0;

    while (index < line.count) {
        if (state.kind == SYNTAX_STATE_MULTILINE_COMMENT) {
            if (line_matches_at(line, index, "{-")) {
                fill_syntax_tokens(output_tokens, index, 2, SYNTAX_TOKEN_COMMENT);

                index += 2;

                if (state.depth < UINT8_MAX) {
                    state.depth += 1;
                }
            } else if (line_matches_at(line, index, "-}")) {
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

        if (line_matches_at(line, index, "--")) {
            fill_syntax_tokens(output_tokens, index, line.count - index, SYNTAX_TOKEN_COMMENT);
            break;
        }

        if (line_matches_at(line, index, "{-")) {
            fill_syntax_tokens(output_tokens, index, 2, SYNTAX_TOKEN_COMMENT);

            index += 2;

            state.kind  = SYNTAX_STATE_MULTILINE_COMMENT;
            state.depth = 1;

            continue;
        }

        u8   byte                    = line.data[index];
        bool previous_was_identifier = (index > 0 && (is_syntax_identifier_character(line.data[index - 1]) || line.data[index - 1] == '\''));

        if (byte == '"') {
            index = syntax_scan_quoted_string(line, index, output_tokens);
            continue;
        }

        if (!previous_was_identifier && byte == '\'') {
            index = syntax_scan_quoted_string(line, index, output_tokens);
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

const Syntax_Definition haskell_syntax_definition = {
    .name                      = "Haskell",
    .extensions                = haskell_extensions,
    .extension_count           = (int)(sizeof(haskell_extensions) / sizeof(haskell_extensions[0])),
    .single_line_comment       = "--",
    .multiline_comment_start   = "{-",
    .multiline_comment_end     = "-}",
    .nested_multiline_comments = true,
    .highlight_strings         = true,
    .highlight_characters      = true,
    .highlight_numbers         = true,
    .keywords                  = haskell_keywords,
    .keyword_count             = (int)(sizeof(haskell_keywords) / sizeof(haskell_keywords[0])),
    .types                     = haskell_types,
    .type_count                = (int)(sizeof(haskell_types) / sizeof(haskell_types[0])),
    .highlight_line            = haskell_highlight_line,
};

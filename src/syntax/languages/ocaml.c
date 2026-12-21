const char *const ocaml_extensions[] = {
    ".ml",
    ".mli",
};

const char *const ocaml_keywords[] = {
    "and",
    "as",
    "asr",
    "assert",
    "begin",
    "class",
    "constraint",
    "do",
    "done",
    "downto",
    "else",
    "end",
    "exception",
    "external",
    "false",
    "for",
    "fun",
    "function",
    "functor",
    "if",
    "in",
    "include",
    "inherit",
    "initializer",
    "land",
    "lazy",
    "let",
    "lor",
    "lsl",
    "lsr",
    "lxor",
    "match",
    "method",
    "mod",
    "module",
    "mutable",
    "new",
    "nonrec",
    "object",
    "of",
    "open",
    "or",
    "private",
    "rec",
    "sig",
    "struct",
    "then",
    "to",
    "true",
    "try",
    "type",
    "val",
    "virtual",
    "when",
    "while",
    "with",
};

const char *const ocaml_types[] = {
    "None",
    "Some",
    "array",
    "bool",
    "bytes",
    "char",
    "exn",
    "float",
    "int",
    "int32",
    "int64",
    "list",
    "nativeint",
    "option",
    "ref",
    "result",
    "string",
    "unit",
};

int ocaml_scan_single_quote(String line, int start_index, u8 *output_tokens) {
    int index = start_index + 1;

    if (index >= line.count) {
        return start_index + 1;
    }

    if (line.data[index] == '\\') {
        return syntax_scan_quoted_string(line, start_index, output_tokens);
    }

    if (index + 1 < line.count && line.data[index + 1] == '\'') {
        fill_syntax_tokens(output_tokens, start_index, 3, SYNTAX_TOKEN_STRING);
        return start_index + 3;
    }

    if (is_syntax_identifier_start(line.data[index])) {
        while (index < line.count && is_syntax_identifier_character(line.data[index])) {
            index += 1;
        }

        fill_syntax_tokens(output_tokens, start_index, index - start_index, SYNTAX_TOKEN_TYPE);

        return index;
    }

    return start_index + 1;
}

Syntax_Line_State ocaml_highlight_line(const Syntax_Definition *syntax, String line, Syntax_Line_State state, u8 *output_tokens) {
    int index = 0;

    while (index < line.count) {
        if (state.kind == SYNTAX_STATE_MULTILINE_COMMENT) {
            if (line_matches_at(line, index, "(*")) {
                fill_syntax_tokens(output_tokens, index, 2, SYNTAX_TOKEN_COMMENT);

                index += 2;

                if (state.depth < UINT8_MAX) {
                    state.depth += 1;
                }
            } else if (line_matches_at(line, index, "*)")) {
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

        if (line_matches_at(line, index, "(*")) {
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
            index = ocaml_scan_single_quote(line, index, output_tokens);
            continue;
        }

        if (!previous_was_identifier && (is_syntax_digit(byte) || (byte == '.' && index + 1 < line.count && is_syntax_digit(line.data[index + 1])))) {
            index = syntax_scan_number(line, index, output_tokens);
            continue;
        }

        if (is_syntax_identifier_start(byte)) {
            int word_start = index;

            index         += 1;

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

const Syntax_Definition ocaml_syntax_definition = {
    .name                      = "OCaml",
    .extensions                = ocaml_extensions,
    .extension_count           = (int)(sizeof(ocaml_extensions) / sizeof(ocaml_extensions[0])),
    .multiline_comment_start   = "(*",
    .multiline_comment_end     = "*)",
    .nested_multiline_comments = true,
    .highlight_strings         = true,
    .highlight_characters      = true,
    .highlight_numbers         = true,
    .keywords                  = ocaml_keywords,
    .keyword_count             = (int)(sizeof(ocaml_keywords) / sizeof(ocaml_keywords[0])),
    .types                     = ocaml_types,
    .type_count                = (int)(sizeof(ocaml_types) / sizeof(ocaml_types[0])),
    .highlight_line            = ocaml_highlight_line,
};

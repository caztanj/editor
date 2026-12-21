const char *const hcl_extensions[] = {
    ".tf",
    ".tfvars",
    ".hcl",
};

const char *const hcl_keywords[] = {
    "data",
    "dynamic",
    "false",
    "for",
    "if",
    "in",
    "locals",
    "module",
    "null",
    "output",
    "provider",
    "resource",
    "terraform",
    "true",
    "variable",
};

const char *const hcl_types[] = {
    "any",
    "bool",
    "list",
    "map",
    "number",
    "object",
    "set",
    "string",
    "tuple",
};

Syntax_Line_State hcl_highlight_line(const Syntax_Definition *syntax, String line, Syntax_Line_State state, u8 *output_tokens) {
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

        u8 byte = line.data[index];

        if (byte == '#' || line_matches_at(line, index, "//")) {
            fill_syntax_tokens(output_tokens, index, line.count - index, SYNTAX_TOKEN_COMMENT);
            break;
        }

        if (line_matches_at(line, index, "/*")) {
            fill_syntax_tokens(output_tokens, index, 2, SYNTAX_TOKEN_COMMENT);

            index += 2;

            state.kind  = SYNTAX_STATE_MULTILINE_COMMENT;

            continue;
        }

        if (byte == '"') {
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

const Syntax_Definition hcl_syntax_definition = {
    .name                    = "HCL",
    .extensions              = hcl_extensions,
    .extension_count         = (int)(sizeof(hcl_extensions) / sizeof(hcl_extensions[0])),
    .single_line_comment     = "#",
    .multiline_comment_start = "/*",
    .multiline_comment_end   = "*/",
    .highlight_strings       = true,
    .highlight_numbers       = true,
    .keywords                = hcl_keywords,
    .keyword_count           = (int)(sizeof(hcl_keywords) / sizeof(hcl_keywords[0])),
    .types                   = hcl_types,
    .type_count              = (int)(sizeof(hcl_types) / sizeof(hcl_types[0])),
    .highlight_line          = hcl_highlight_line,
};

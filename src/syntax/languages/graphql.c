const char *const graphql_extensions[] = {
    ".graphql",
    ".gql",
};

const char *const graphql_keywords[] = {
    "directive",
    "enum",
    "extend",
    "false",
    "fragment",
    "implements",
    "input",
    "interface",
    "mutation",
    "null",
    "on",
    "query",
    "repeatable",
    "scalar",
    "schema",
    "subscription",
    "true",
    "type",
    "union",
};

const char *const graphql_types[] = {
    "Boolean",
    "Float",
    "ID",
    "Int",
    "String",
};

Syntax_Line_State graphql_highlight_line(const Syntax_Definition *syntax, String line, Syntax_Line_State state, u8 *output_tokens) {
    int index = 0;

    while (index < line.count) {
        if (state.kind == SYNTAX_STATE_MULTILINE_STRING) {
            if (line.data[index] == '\\') {
                int step = (index + 1 < line.count) ? 2 : 1;

                fill_syntax_tokens(output_tokens, index, step, SYNTAX_TOKEN_STRING);

                index += step;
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

        u8 byte = line.data[index];

        if (byte == '#') {
            fill_syntax_tokens(output_tokens, index, line.count - index, SYNTAX_TOKEN_COMMENT);
            break;
        }

        if (line_matches_at(line, index, "\"\"\"")) {
            fill_syntax_tokens(output_tokens, index, 3, SYNTAX_TOKEN_STRING);

            index += 3;

            state.kind  = SYNTAX_STATE_MULTILINE_STRING;

            continue;
        }

        if (byte == '"') {
            index = syntax_scan_quoted_string(line, index, output_tokens);
            continue;
        }

        bool previous_was_identifier = (index > 0 && is_syntax_identifier_character(line.data[index - 1]));

        if (!previous_was_identifier && (byte == '@' || byte == '$') && index + 1 < line.count && is_syntax_identifier_start(line.data[index + 1])) {
            int token_start = index;

            index += 1;

            while (index < line.count && is_syntax_identifier_character(line.data[index])) {
                index += 1;
            }

            fill_syntax_tokens(output_tokens, token_start, index - token_start, SYNTAX_TOKEN_PREPROCESSOR);

            continue;
        }

        if (!previous_was_identifier && byte == '-' && index + 1 < line.count && is_syntax_digit(line.data[index + 1])) {
            fill_syntax_tokens(output_tokens, index, 1, SYNTAX_TOKEN_NUMBER);

            index = syntax_scan_number(line, index + 1, output_tokens);

            continue;
        }

        if (!previous_was_identifier && is_syntax_digit(byte)) {
            index = syntax_scan_number(line, index, output_tokens);
            continue;
        }

        if (is_syntax_identifier_start(byte)) {
            int word_start = index;

            index += 1;

            while (index < line.count && is_syntax_identifier_character(line.data[index])) {
                index += 1;
            }

            if (!previous_was_identifier) {
                String word = slice(line, word_start, index - word_start);
                syntax_highlight_word(syntax, word, word_start, false, output_tokens);
            }

            continue;
        }

        index += 1;
    }

    return state;
}

const Syntax_Definition graphql_syntax_definition = {
    .name                = "GraphQL",
    .extensions          = graphql_extensions,
    .extension_count     = (int)(sizeof(graphql_extensions) / sizeof(graphql_extensions[0])),
    .single_line_comment = "#",
    .highlight_strings   = true,
    .highlight_numbers   = true,
    .keywords            = graphql_keywords,
    .keyword_count       = (int)(sizeof(graphql_keywords) / sizeof(graphql_keywords[0])),
    .types               = graphql_types,
    .type_count          = (int)(sizeof(graphql_types) / sizeof(graphql_types[0])),
    .highlight_line      = graphql_highlight_line,
};

const char *const lua_extensions[] = {
    ".lua",
};

const char *const lua_interpreters[] = {
    "lua",
    "luajit",
    "lua5.1",
    "lua5.2",
    "lua5.3",
    "lua5.4",
};

const char *const lua_keywords[] = {
    "and",
    "break",
    "do",
    "else",
    "elseif",
    "end",
    "false",
    "for",
    "function",
    "goto",
    "if",
    "in",
    "local",
    "nil",
    "not",
    "or",
    "repeat",
    "return",
    "then",
    "true",
    "until",
    "while",
};

const char *const lua_types[] = {
    "_G",
    "_VERSION",
    "coroutine",
    "debug",
    "io",
    "math",
    "os",
    "package",
    "self",
    "string",
    "table",
    "utf8",
};

int lua_match_long_bracket_open(String line, int index, int *output_level) {
    if (index >= line.count || line.data[index] != '[') {
        return 0;
    }

    int scan = index + 1;
    while (scan < line.count && line.data[scan] == '=') {
        scan += 1;
    }

    if (scan < line.count && line.data[scan] == '[') {
        *output_level = scan - (index + 1);
        return scan - index + 1;
    }

    return 0;
}

int lua_match_long_bracket_close(String line, int index, int level) {
    int total_length = level + 2;

    if (index + total_length > line.count || line.data[index] != ']') {
        return 0;
    }

    for (int offset = 1; offset <= level; offset++) {
        if (line.data[index + offset] != '=') {
            return 0;
        }
    }

    if (line.data[index + 1 + level] != ']') {
        return 0;
    }

    return total_length;
}

Syntax_Line_State lua_highlight_line(const Syntax_Definition *syntax, String line, Syntax_Line_State state, u8 *output_tokens) {
    if (state.kind == SYNTAX_STATE_NORMAL && line.count >= 2 && line.data[0] == '#' && line.data[1] == '!') {
        fill_syntax_tokens(output_tokens, 0, line.count, SYNTAX_TOKEN_COMMENT);
        return state;
    }

    int index = 0;

    while (index < line.count) {
        if (state.kind == SYNTAX_STATE_MULTILINE_COMMENT || state.kind == SYNTAX_STATE_MULTILINE_STRING) {
            Syntax_Token token = (state.kind == SYNTAX_STATE_MULTILINE_COMMENT) ? SYNTAX_TOKEN_COMMENT : SYNTAX_TOKEN_STRING;

            int close_length = lua_match_long_bracket_close(line, index, (int)state.depth);

            if (close_length > 0) {
                fill_syntax_tokens(output_tokens, index, close_length, token);

                index += close_length;

                state.kind   = SYNTAX_STATE_NORMAL;
                state.depth  = 0;
            } else {
                fill_syntax_tokens(output_tokens, index, 1, token);
                index += 1;
            }

            continue;
        }

        if (line_matches_at(line, index, "--")) {
            int bracket_level  = 0;
            int bracket_length = lua_match_long_bracket_open(line, index + 2, &bracket_level);

            if (bracket_length > 0) {
                int token_length = 2 + bracket_length;

                fill_syntax_tokens(output_tokens, index, token_length, SYNTAX_TOKEN_COMMENT);

                index += token_length;

                state.kind  = SYNTAX_STATE_MULTILINE_COMMENT;
                state.depth = (u8)MIN(bracket_level, UINT8_MAX);

                continue;
            }

            fill_syntax_tokens(output_tokens, index, line.count - index, SYNTAX_TOKEN_COMMENT);

            break;
        }

        u8 byte = line.data[index];

        if (byte == '[') {
            int bracket_level  = 0;
            int bracket_length = lua_match_long_bracket_open(line, index, &bracket_level);

            if (bracket_length > 0) {
                fill_syntax_tokens(output_tokens, index, bracket_length, SYNTAX_TOKEN_STRING);

                index += bracket_length;

                state.kind  = SYNTAX_STATE_MULTILINE_STRING;
                state.depth = (u8)MIN(bracket_level, UINT8_MAX);

                continue;
            }
        }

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

            bool preceded_by_dot   = (word_start > 0 && line.data[word_start - 1] == '.' && !(word_start >= 2 && line.data[word_start - 2] == '.'));
            bool preceded_by_colon = (word_start > 0 && line.data[word_start - 1] == ':');

            if (!preceded_by_dot && !preceded_by_colon) {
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

const Syntax_Definition lua_syntax_definition = {
    .name                 = "Lua",
    .extensions           = lua_extensions,
    .extension_count      = (int)(sizeof(lua_extensions) / sizeof(lua_extensions[0])),
    .interpreters         = lua_interpreters,
    .interpreter_count    = (int)(sizeof(lua_interpreters) / sizeof(lua_interpreters[0])),
    .single_line_comment  = "--",
    .highlight_strings    = true,
    .highlight_characters = true,
    .highlight_numbers    = true,
    .keywords             = lua_keywords,
    .keyword_count        = (int)(sizeof(lua_keywords) / sizeof(lua_keywords[0])),
    .types                = lua_types,
    .type_count           = (int)(sizeof(lua_types) / sizeof(lua_types[0])),
    .highlight_line       = lua_highlight_line,
};

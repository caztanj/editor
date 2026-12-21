const char *const rust_extensions[] = {
    ".rs",
};

const char *const rust_keywords[] = {
    "Self",
    "as",
    "async",
    "await",
    "break",
    "const",
    "continue",
    "crate",
    "dyn",
    "else",
    "enum",
    "extern",
    "false",
    "fn",
    "for",
    "if",
    "impl",
    "in",
    "let",
    "loop",
    "match",
    "mod",
    "move",
    "mut",
    "pub",
    "ref",
    "return",
    "self",
    "static",
    "struct",
    "super",
    "trait",
    "true",
    "type",
    "unsafe",
    "use",
    "where",
    "while",
};

const char *const rust_types[] = {
    "Box",
    "Err",
    "None",
    "Ok",
    "Option",
    "Result",
    "Some",
    "String",
    "Vec",
    "bool",
    "char",
    "f32",
    "f64",
    "i128",
    "i16",
    "i32",
    "i64",
    "i8",
    "isize",
    "str",
    "u128",
    "u16",
    "u32",
    "u64",
    "u8",
    "usize",
};

int rust_match_raw_string_open(String line, int index, int *output_hash_count) {
    int scan = index;

    if (scan < line.count && line.data[scan] == 'b') {
        scan += 1;
    }

    if (scan >= line.count || line.data[scan] != 'r') {
        return 0;
    }

    scan += 1;

    int hash_start = scan;

    while (scan < line.count && line.data[scan] == '#') {
        scan += 1;
    }

    if (scan < line.count && line.data[scan] == '"') {
        *output_hash_count = scan - hash_start;
        return (scan - index) + 1;
    }

    return 0;
}

int rust_match_raw_string_close(String line, int index, int hash_count) {
    if (index + hash_count >= line.count || line.data[index] != '"') {
        return 0;
    }

    for (int offset = 1; offset <= hash_count; offset++) {
        if (line.data[index + offset] != '#') {
            return 0;
        }
    }

    return hash_count + 1;
}

int rust_scan_single_quote(String line, int start_index, u8 *output_tokens) {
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

    if (line.data[index] >= 0x80) {
        int scan = index + 1;

        while (scan < line.count && scan - index < 5) {
            if (line.data[scan] == '\'') {
                fill_syntax_tokens(output_tokens, start_index, (scan + 1) - start_index, SYNTAX_TOKEN_STRING);
                return scan + 1;
            }

            scan += 1;
        }
    }

    if (is_syntax_identifier_start(line.data[index])) {
        while (index < line.count && is_syntax_identifier_character(line.data[index])) {
            index += 1;
        }

        fill_syntax_tokens(output_tokens, start_index, index - start_index, SYNTAX_TOKEN_PREPROCESSOR);

        return index;
    }

    return start_index + 1;
}

Syntax_Line_State rust_highlight_line(const Syntax_Definition *syntax, String line, Syntax_Line_State state, u8 *output_tokens) {
    int index = 0;

    while (index < line.count) {
        if (state.kind == SYNTAX_STATE_MULTILINE_COMMENT) {
            if (line_matches_at(line, index, "/*")) {
                fill_syntax_tokens(output_tokens, index, 2, SYNTAX_TOKEN_COMMENT);

                index += 2;

                if (state.depth < UINT8_MAX) {
                    state.depth += 1;
                }
            } else if (line_matches_at(line, index, "*/")) {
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

        if (state.kind == SYNTAX_STATE_MULTILINE_STRING) {
            int close_length = rust_match_raw_string_close(line, index, (int)state.depth);

            if (close_length > 0) {
                fill_syntax_tokens(output_tokens, index, close_length, SYNTAX_TOKEN_STRING);

                index += close_length;

                state.kind  = SYNTAX_STATE_NORMAL;
                state.depth = 0;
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
            state.depth = 1;

            continue;
        }

        u8   byte                    = line.data[index];
        bool previous_was_identifier = (index > 0 && is_syntax_identifier_character(line.data[index - 1]));

        if (!previous_was_identifier && (line_matches_at(line, index, "#[") || line_matches_at(line, index, "#!["))) {
            int attribute_start = index;
            int depth           = 1;

            index += (line.data[index + 1] == '!') ? 3 : 2;

            while (index < line.count && depth > 0) {
                if (line.data[index] == '[') {
                    depth += 1;
                } else if (line.data[index] == ']') {
                    depth -= 1;
                }

                index += 1;
            }

            fill_syntax_tokens(output_tokens, attribute_start, index - attribute_start, SYNTAX_TOKEN_PREPROCESSOR);

            continue;
        }

        if (!previous_was_identifier) {
            int hash_count      = 0;
            int raw_open_length = rust_match_raw_string_open(line, index, &hash_count);

            if (raw_open_length > 0) {
                fill_syntax_tokens(output_tokens, index, raw_open_length, SYNTAX_TOKEN_STRING);

                index += raw_open_length;

                state.kind  = SYNTAX_STATE_MULTILINE_STRING;
                state.depth = (u8)MIN(hash_count, UINT8_MAX);

                continue;
            }

            if (byte == 'b' && index + 1 < line.count && line.data[index + 1] == '"') {
                fill_syntax_tokens(output_tokens, index, 1, SYNTAX_TOKEN_STRING);

                index = syntax_scan_quoted_string(line, index + 1, output_tokens);

                continue;
            }
        }

        if (byte == '"') {
            index = syntax_scan_quoted_string(line, index, output_tokens);
            continue;
        }

        if (byte == '\'') {
            index = rust_scan_single_quote(line, index, output_tokens);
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

            if (index < line.count && line.data[index] == '!' && (index + 1 >= line.count || line.data[index + 1] != '=')) {
                index += 1;

                fill_syntax_tokens(output_tokens, word_start, index - word_start, SYNTAX_TOKEN_PREPROCESSOR);

                continue;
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

const Syntax_Definition rust_syntax_definition = {
    .name                      = "Rust",
    .extensions                = rust_extensions,
    .extension_count           = (int)(sizeof(rust_extensions) / sizeof(rust_extensions[0])),
    .single_line_comment       = "//",
    .multiline_comment_start   = "/*",
    .multiline_comment_end     = "*/",
    .nested_multiline_comments = true,
    .highlight_strings         = true,
    .highlight_characters      = true,
    .highlight_numbers         = true,
    .keywords                  = rust_keywords,
    .keyword_count             = (int)(sizeof(rust_keywords) / sizeof(rust_keywords[0])),
    .types                     = rust_types,
    .type_count                = (int)(sizeof(rust_types) / sizeof(rust_types[0])),
    .highlight_line            = rust_highlight_line,
};

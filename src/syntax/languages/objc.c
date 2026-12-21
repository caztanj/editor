const char *const objc_extensions[] = {
    ".m",
    ".mm",
};

const char *const objc_keywords[] = {
    "NO",
    "NULL",
    "YES",
    "auto",
    "break",
    "case",
    "const",
    "continue",
    "default",
    "do",
    "else",
    "enum",
    "extern",
    "false",
    "for",
    "goto",
    "if",
    "inline",
    "nil",
    "nullptr",
    "register",
    "restrict",
    "return",
    "self",
    "sizeof",
    "static",
    "struct",
    "super",
    "switch",
    "true",
    "typedef",
    "union",
    "volatile",
    "while",
};

const char *const objc_types[] = {
    "BOOL",
    "CGFloat",
    "Class",
    "FILE",
    "IMP",
    "NSArray",
    "NSData",
    "NSDictionary",
    "NSError",
    "NSInteger",
    "NSNumber",
    "NSObject",
    "NSString",
    "NSUInteger",
    "NSURL",
    "SEL",
    "bool",
    "char",
    "double",
    "float",
    "id",
    "instancetype",
    "int",
    "int16_t",
    "int32_t",
    "int64_t",
    "int8_t",
    "long",
    "short",
    "signed",
    "size_t",
    "uint16_t",
    "uint32_t",
    "uint64_t",
    "uint8_t",
    "unsigned",
    "void",
};

Syntax_Line_State objc_highlight_line(const Syntax_Definition *syntax, String line, Syntax_Line_State state, u8 *output_tokens) {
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

            int word_start = directive_end;

            while (directive_end < line.count && is_syntax_identifier_character(line.data[directive_end])) {
                directive_end += 1;
            }

            fill_syntax_tokens(output_tokens, directive_start, directive_end - directive_start, SYNTAX_TOKEN_PREPROCESSOR);

            index = directive_end;

            String directive_word = slice(line, word_start, directive_end - word_start);

            if (cstring_matches_slice(directive_word, "import") || cstring_matches_slice(directive_word, "include")) {
                while (index < line.count && (line.data[index] == ' ' || line.data[index] == '\t')) {
                    index += 1;
                }

                if (index < line.count && line.data[index] == '<') {
                    int angle_start = index;

                    index += 1;

                    while (index < line.count && line.data[index] != '>') {
                        index += 1;
                    }

                    if (index < line.count && line.data[index] == '>') {
                        index += 1;
                    }

                    fill_syntax_tokens(output_tokens, angle_start, index - angle_start, SYNTAX_TOKEN_STRING);
                }
            }
        }
    }

    while (index < line.count) {
        if (state.kind == SYNTAX_STATE_MULTILINE_COMMENT) {
            if (line_matches_at(line, index, "*/")) {
                fill_syntax_tokens(output_tokens, index, 2, SYNTAX_TOKEN_COMMENT);

                index += 2;

                state.kind = SYNTAX_STATE_NORMAL;
            } else {
                fill_syntax_tokens(output_tokens, index, 1, SYNTAX_TOKEN_COMMENT);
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

        u8 byte = line.data[index];

        if (line_matches_at(line, index, "@\"")) {
            fill_syntax_tokens(output_tokens, index, 1, SYNTAX_TOKEN_STRING);

            index = syntax_scan_quoted_string(line, index + 1, output_tokens);

            continue;
        }

        bool previous_was_identifier = (index > 0 && is_syntax_identifier_character(line.data[index - 1]));

        if (!previous_was_identifier && byte == '@' && index + 1 < line.count && is_syntax_identifier_start(line.data[index + 1])) {
            int at_start = index;

            index += 1;

            while (index < line.count && is_syntax_identifier_character(line.data[index])) {
                index += 1;
            }

            fill_syntax_tokens(output_tokens, at_start, index - at_start, SYNTAX_TOKEN_KEYWORD);

            continue;
        }

        if (byte == '"' || byte == '\'') {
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

const Syntax_Definition objc_syntax_definition = {
    .name                    = "Objective-C",
    .extensions              = objc_extensions,
    .extension_count         = (int)(sizeof(objc_extensions) / sizeof(objc_extensions[0])),
    .single_line_comment     = "//",
    .multiline_comment_start = "/*",
    .multiline_comment_end   = "*/",
    .preprocessor_prefix     = '#',
    .highlight_strings       = true,
    .highlight_characters    = true,
    .highlight_numbers       = true,
    .keywords                = objc_keywords,
    .keyword_count           = (int)(sizeof(objc_keywords) / sizeof(objc_keywords[0])),
    .types                   = objc_types,
    .type_count              = (int)(sizeof(objc_types) / sizeof(objc_types[0])),
    .highlight_line          = objc_highlight_line,
};

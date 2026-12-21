const char *const c_extensions[] = {
    ".c",
    ".h",
};

const char *const c_keywords[] = {
    "NULL",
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
    "register",
    "restrict",
    "return",
    "sizeof",
    "static",
    "struct",
    "switch",
    "true",
    "typedef",
    "union",
    "volatile",
    "while",
};

const char *const c_types[] = {
    "FILE",
    "bool",
    "char",
    "double",
    "float",
    "float32",
    "float64",
    "int",
    "int16_t",
    "int32_t",
    "int64_t",
    "int8_t",
    "long",
    "s16",
    "s32",
    "s64",
    "s8",
    "short",
    "signed",
    "size_t",
    "u16",
    "u32",
    "u64",
    "u8",
    "uint16_t",
    "uint32_t",
    "uint64_t",
    "uint8_t",
    "unsigned",
    "void",
};

Syntax_Line_State c_highlight_line(const Syntax_Definition *syntax, String line, Syntax_Line_State state, u8 *output_tokens) {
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

            if (cstring_matches_slice(directive_word, "include")) {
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

    return syntax_highlight_generic_line_from(syntax, line, index, state, output_tokens);
}

const Syntax_Definition c_syntax_definition = {
    .name                    = "C",
    .extensions              = c_extensions,
    .extension_count         = (int)(sizeof(c_extensions) / sizeof(c_extensions[0])),
    .single_line_comment     = "//",
    .multiline_comment_start = "/*",
    .multiline_comment_end   = "*/",
    .preprocessor_prefix     = '#',
    .highlight_strings       = true,
    .highlight_characters    = true,
    .highlight_numbers       = true,
    .keywords                = c_keywords,
    .keyword_count           = (int)(sizeof(c_keywords) / sizeof(c_keywords[0])),
    .types                   = c_types,
    .type_count              = (int)(sizeof(c_types) / sizeof(c_types[0])),
    .highlight_line          = c_highlight_line,
};

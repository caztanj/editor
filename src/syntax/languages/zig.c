const char *const zig_extensions[] = {
    ".zig",
    ".zon",
};

const char *const zig_keywords[] = {
    "addrspace",
    "align",
    "allowzero",
    "and",
    "asm",
    "async",
    "await",
    "break",
    "callconv",
    "catch",
    "comptime",
    "const",
    "continue",
    "defer",
    "else",
    "enum",
    "errdefer",
    "error",
    "export",
    "extern",
    "false",
    "fn",
    "for",
    "if",
    "inline",
    "linksection",
    "noalias",
    "noinline",
    "nosuspend",
    "null",
    "opaque",
    "or",
    "orelse",
    "packed",
    "pub",
    "resume",
    "return",
    "struct",
    "suspend",
    "switch",
    "test",
    "threadlocal",
    "true",
    "try",
    "undefined",
    "union",
    "unreachable",
    "var",
    "volatile",
    "while",
};

const char *const zig_types[] = {
    "anyerror",
    "anyframe",
    "anyopaque",
    "anytype",
    "bool",
    "c_char",
    "c_int",
    "c_long",
    "c_longdouble",
    "c_longlong",
    "c_short",
    "c_uint",
    "c_ulong",
    "c_ulonglong",
    "c_ushort",
    "comptime_float",
    "comptime_int",
    "f128",
    "f16",
    "f32",
    "f64",
    "f80",
    "i128",
    "i16",
    "i32",
    "i64",
    "i8",
    "isize",
    "noreturn",
    "type",
    "u128",
    "u16",
    "u32",
    "u64",
    "u8",
    "usize",
    "void",
};

bool is_zig_arbitrary_integer_type(String word) {
    if (word.count < 2 || (word.data[0] != 'i' && word.data[0] != 'u')) {
        return false;
    }

    for (int i = 1; i < word.count; i++) {
        if (!is_syntax_digit(word.data[i])) {
            return false;
        }
    }

    return true;
}

Syntax_Line_State zig_highlight_line(const Syntax_Definition *syntax, String line, Syntax_Line_State state, u8 *output_tokens) {
    int index = 0;

    while (index < line.count) {
        if (line_matches_at(line, index, "//")) {
            fill_syntax_tokens(output_tokens, index, line.count - index, SYNTAX_TOKEN_COMMENT);
            break;
        }

        if (line_matches_at(line, index, "\\\\")) {
            fill_syntax_tokens(output_tokens, index, line.count - index, SYNTAX_TOKEN_STRING);
            break;
        }

        u8 byte = line.data[index];

        if (byte == '"' || byte == '\'') {
            index = syntax_scan_quoted_string(line, index, output_tokens);
            continue;
        }

        bool previous_was_identifier = (index > 0 && is_syntax_identifier_character(line.data[index - 1]));

        if (!previous_was_identifier && byte == '@' && index + 1 < line.count && is_syntax_identifier_start(line.data[index + 1])) {
            int builtin_start = index;

            index += 1;

            while (index < line.count && is_syntax_identifier_character(line.data[index])) {
                index += 1;
            }

            fill_syntax_tokens(output_tokens, builtin_start, index - builtin_start, SYNTAX_TOKEN_PREPROCESSOR);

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

            bool is_property_name = (word_start > 0 && line.data[word_start - 1] == '.' && !(word_start >= 2 && line.data[word_start - 2] == '.'));

            if (!is_property_name) {
                String word = slice(line, word_start, index - word_start);

                if (syntax_list_contains(syntax->keywords, syntax->keyword_count, word)) {
                    fill_syntax_tokens(output_tokens, word_start, word.count, SYNTAX_TOKEN_KEYWORD);
                } else if (syntax_list_contains(syntax->types, syntax->type_count, word) || is_zig_arbitrary_integer_type(word)) {
                    fill_syntax_tokens(output_tokens, word_start, word.count, SYNTAX_TOKEN_TYPE);
                }
            }
            continue;
        }

        index += 1;
    }

    return state;
}

const Syntax_Definition zig_syntax_definition = {
    .name                 = "Zig",
    .extensions           = zig_extensions,
    .extension_count      = (int)(sizeof(zig_extensions) / sizeof(zig_extensions[0])),
    .single_line_comment  = "//",
    .highlight_strings    = true,
    .highlight_characters = true,
    .highlight_numbers    = true,
    .keywords             = zig_keywords,
    .keyword_count        = (int)(sizeof(zig_keywords) / sizeof(zig_keywords[0])),
    .types                = zig_types,
    .type_count           = (int)(sizeof(zig_types) / sizeof(zig_types[0])),
    .highlight_line       = zig_highlight_line,
};

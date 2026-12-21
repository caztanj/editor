const char *const assembly_extensions[] = {
    ".s",
    ".asm",
    ".nasm",
};

const char *const assembly_keywords[] = {
    "adc",
    "add",
    "adr",
    "adrp",
    "and",
    "b",
    "bl",
    "blr",
    "br",
    "call",
    "cbnz",
    "cbz",
    "cmp",
    "csel",
    "dec",
    "div",
    "eor",
    "hlt",
    "idiv",
    "imul",
    "inc",
    "int",
    "ja",
    "jae",
    "jb",
    "jbe",
    "je",
    "jg",
    "jge",
    "jl",
    "jle",
    "jmp",
    "jne",
    "jnz",
    "jz",
    "ldp",
    "ldr",
    "lea",
    "leave",
    "lsl",
    "lsr",
    "mov",
    "movk",
    "movsx",
    "movz",
    "movzx",
    "mul",
    "neg",
    "nop",
    "not",
    "or",
    "pop",
    "push",
    "ret",
    "rol",
    "ror",
    "sal",
    "sar",
    "sbb",
    "shl",
    "shr",
    "stp",
    "str",
    "sub",
    "svc",
    "syscall",
    "test",
    "ud2",
    "xchg",
    "xor",
};

const char *const assembly_types[] = {
    "al",
    "ax",
    "bh",
    "bp",
    "bpl",
    "bx",
    "byte",
    "ch",
    "cl",
    "cx",
    "dh",
    "di",
    "dil",
    "dl",
    "dword",
    "dx",
    "eax",
    "ebp",
    "ebx",
    "ecx",
    "edi",
    "edx",
    "esi",
    "esp",
    "lr",
    "qword",
    "r10",
    "r11",
    "r12",
    "r13",
    "r14",
    "r15",
    "r8",
    "r9",
    "rax",
    "rbp",
    "rbx",
    "rcx",
    "rdi",
    "rdx",
    "rip",
    "rsi",
    "rsp",
    "si",
    "sil",
    "sp",
    "spl",
    "word",
    "wzr",
    "x0",
    "x1",
    "x2",
    "x29",
    "x3",
    "x30",
    "x4",
    "x5",
    "x6",
    "x7",
    "xmm0",
    "xmm1",
    "xmm2",
    "xmm3",
    "xzr",
};

Syntax_Line_State assembly_highlight_line(const Syntax_Definition *syntax, String line, Syntax_Line_State state, u8 *output_tokens) {
    int index = 0;

    while (index < line.count) {
        if (state.kind == SYNTAX_STATE_MULTILINE_COMMENT) {
            if (line_matches_at(line, index, "*/")) {
                fill_syntax_tokens(output_tokens, index, 2, SYNTAX_TOKEN_COMMENT);
                index      += 2;
                state.kind = SYNTAX_STATE_NORMAL;
            } else {
                fill_syntax_tokens(output_tokens, index, 1, SYNTAX_TOKEN_COMMENT);
                index += 1;
            }

            continue;
        }

        u8 byte = line.data[index];

        if (byte == ';' || byte == '#' || line_matches_at(line, index, "//")) {
            fill_syntax_tokens(output_tokens, index, line.count - index, SYNTAX_TOKEN_COMMENT);
            break;
        }

        if (line_matches_at(line, index, "/*")) {
            fill_syntax_tokens(output_tokens, index, 2, SYNTAX_TOKEN_COMMENT);

            index += 2;

            state.kind = SYNTAX_STATE_MULTILINE_COMMENT;

            continue;
        }

        if (byte == '"' || byte == '\'') {
            index = syntax_scan_quoted_string(line, index, output_tokens);
            continue;
        }

        bool previous_was_identifier = (index > 0 && is_syntax_identifier_character(line.data[index - 1]));

        if (!previous_was_identifier && byte == '.' && index + 1 < line.count && is_syntax_identifier_start(line.data[index + 1])) {
            int directive_start = index;

            index += 1;

            while (index < line.count && is_syntax_identifier_character(line.data[index])) {
                index += 1;
            }

            fill_syntax_tokens(output_tokens, directive_start, index - directive_start, SYNTAX_TOKEN_PREPROCESSOR);

            continue;
        }

        if (!previous_was_identifier && byte == '%' && index + 1 < line.count && is_syntax_identifier_start(line.data[index + 1])) {
            int register_start = index;

            index += 1;

            while (index < line.count && is_syntax_identifier_character(line.data[index])) {
                index += 1;
            }

            fill_syntax_tokens(output_tokens, register_start, index - register_start, SYNTAX_TOKEN_TYPE);

            continue;
        }

        if (!previous_was_identifier && byte == '$' && index + 1 < line.count && (is_syntax_digit(line.data[index + 1]) || line.data[index + 1] == '-')) {
            int number_start = index;

            index += 1;

            if (index < line.count && line.data[index] == '-') {
                index += 1;
            }

            if (index < line.count && is_syntax_digit(line.data[index])) {
                index = syntax_scan_number(line, index, output_tokens);
                fill_syntax_tokens(output_tokens, number_start, index - number_start, SYNTAX_TOKEN_NUMBER);
            }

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

            if (index < line.count && line.data[index] == ':') {
                fill_syntax_tokens(output_tokens, word_start, index - word_start, SYNTAX_TOKEN_TYPE);
                continue;
            }

            if (!previous_was_identifier) {
                String word = slice(line, word_start, index - word_start);
                syntax_highlight_word(syntax, word, word_start, true, output_tokens);
            }

            continue;
        }

        index += 1;
    }

    return state;
}

const Syntax_Definition assembly_syntax_definition = {
    .name                    = "Assembly",
    .extensions              = assembly_extensions,
    .extension_count         = (int)(sizeof(assembly_extensions) / sizeof(assembly_extensions[0])),
    .single_line_comment     = ";",
    .multiline_comment_start = "/*",
    .multiline_comment_end   = "*/",
    .highlight_strings       = true,
    .highlight_characters    = true,
    .highlight_numbers       = true,
    .keywords                = assembly_keywords,
    .keyword_count           = (int)(sizeof(assembly_keywords) / sizeof(assembly_keywords[0])),
    .types                   = assembly_types,
    .type_count              = (int)(sizeof(assembly_types) / sizeof(assembly_types[0])),
    .highlight_line          = assembly_highlight_line,
};

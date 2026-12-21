const char *const shell_extensions[] = {
    ".sh",
    ".bash",
    ".zsh",
};

const char *const shell_filenames[] = {
    ".bashrc",
    ".zshrc",
    ".profile",
    ".bash_profile",
    ".zprofile",
};

const char *const shell_interpreters[] = {
    "sh",
    "bash",
    "zsh",
    "dash",
    "ksh",
};

const char *const shell_keywords[] = {
    "break",
    "case",
    "continue",
    "do",
    "done",
    "elif",
    "else",
    "esac",
    "export",
    "false",
    "fi",
    "for",
    "function",
    "if",
    "in",
    "local",
    "readonly",
    "return",
    "select",
    "set",
    "shift",
    "source",
    "then",
    "trap",
    "true",
    "unset",
    "until",
    "while",
};

const char *const shell_types[] = {
    "alias",
    "cd",
    "echo",
    "eval",
    "exec",
    "exit",
    "printf",
    "pwd",
    "read",
    "test",
};

int shell_scan_single_quoted_string(String line, int start_index, u8 *output_tokens) {
    int index = start_index + 1;

    while (index < line.count) {
        if (line.data[index] == '\'') {
            index += 1;
            break;
        }

        index += 1;
    }

    fill_syntax_tokens(output_tokens, start_index, index - start_index, SYNTAX_TOKEN_STRING);

    return index;
}

bool is_shell_comment_start(String line, int index) {
    if (line.data[index] != '#') return false;
    if (index == 0)              return true;

    u8 previous = line.data[index - 1];

    return previous == ' ' || previous == '\t' || previous == ';' || previous == '(' || previous == '|' || previous == '&';
}

bool is_shell_special_variable_character(u8 byte) {
    return byte == '@' || byte == '?' || byte == '#' || byte == '*' || byte == '-' || byte == '!' || byte == '$';
}

Syntax_Line_State shell_highlight_line(const Syntax_Definition *syntax, String line, Syntax_Line_State state, u8 *output_tokens) {
    int index = 0;

    while (index < line.count) {
        if (is_shell_comment_start(line, index)) {
            fill_syntax_tokens(output_tokens, index, line.count - index, SYNTAX_TOKEN_COMMENT);
            break;
        }

        u8 byte = line.data[index];

        if (byte == '\'') {
            index = shell_scan_single_quoted_string(line, index, output_tokens);
            continue;
        }

        if (byte == '"') {
            index = syntax_scan_quoted_string(line, index, output_tokens);
            continue;
        }

        if (byte == '$' && index + 1 < line.count) {
            u8 next = line.data[index + 1];

            if (next == '{') {
                int variable_start = index;

                index += 2;

                while (index < line.count && line.data[index] != '}') {
                    index += 1;
                }

                if (index < line.count && line.data[index] == '}') {
                    index += 1;
                }

                fill_syntax_tokens(output_tokens, variable_start, index - variable_start, SYNTAX_TOKEN_PREPROCESSOR);

                continue;
            }
            if (is_syntax_identifier_start(next) || is_syntax_digit(next) || is_shell_special_variable_character(next)) {
                int variable_start = index;

                index += 2;

                if (is_syntax_identifier_start(next)) {
                    while (index < line.count && is_syntax_identifier_character(line.data[index])) {
                        index += 1;
                    }
                }

                fill_syntax_tokens(output_tokens, variable_start, index - variable_start, SYNTAX_TOKEN_PREPROCESSOR);

                continue;
            }
        }

        bool previous_was_identifier = (index > 0 && is_syntax_identifier_character(line.data[index - 1]));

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

const Syntax_Definition shell_syntax_definition = {
    .name                 = "Shell",
    .extensions           = shell_extensions,
    .extension_count      = (int)(sizeof(shell_extensions) / sizeof(shell_extensions[0])),
    .filenames            = shell_filenames,
    .filename_count       = (int)(sizeof(shell_filenames) / sizeof(shell_filenames[0])),
    .interpreters         = shell_interpreters,
    .interpreter_count    = (int)(sizeof(shell_interpreters) / sizeof(shell_interpreters[0])),
    .single_line_comment  = "#",
    .highlight_strings    = true,
    .highlight_characters = true,
    .highlight_numbers    = true,
    .keywords             = shell_keywords,
    .keyword_count        = (int)(sizeof(shell_keywords) / sizeof(shell_keywords[0])),
    .types                = shell_types,
    .type_count           = (int)(sizeof(shell_types) / sizeof(shell_types[0])),
    .highlight_line       = shell_highlight_line,
};

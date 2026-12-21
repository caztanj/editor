const char *const dockerfile_extensions[] = {
    ".dockerfile",
};

const char *const dockerfile_filenames[] = {
    "Dockerfile",
    "Containerfile",
};

const char *const dockerfile_keywords[] = {
    "add",
    "arg",
    "as",
    "cmd",
    "copy",
    "entrypoint",
    "env",
    "expose",
    "from",
    "healthcheck",
    "label",
    "maintainer",
    "onbuild",
    "run",
    "shell",
    "stopsignal",
    "user",
    "volume",
    "workdir",
};

Syntax_Line_State dockerfile_highlight_line(const Syntax_Definition *syntax, String line, Syntax_Line_State state, u8 *output_tokens) {
    int index = 0;

    while (index < line.count) {
        u8 byte = line.data[index];

        if (byte == '#') {
            fill_syntax_tokens(output_tokens, index, line.count - index, SYNTAX_TOKEN_COMMENT);
            break;
        }

        if (byte == '"' || byte == '\'') {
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
            if (is_syntax_identifier_start(next)) {
                int variable_start = index;

                index += 2;

                while (index < line.count && is_syntax_identifier_character(line.data[index])) {
                    index += 1;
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
                syntax_highlight_word(syntax, word, word_start, true, output_tokens);
            }

            continue;
        }

        index += 1;
    }

    return state;
}

const Syntax_Definition dockerfile_syntax_definition = {
    .name                 = "Dockerfile",
    .extensions           = dockerfile_extensions,
    .extension_count      = (int)(sizeof(dockerfile_extensions) / sizeof(dockerfile_extensions[0])),
    .filenames            = dockerfile_filenames,
    .filename_count       = (int)(sizeof(dockerfile_filenames) / sizeof(dockerfile_filenames[0])),
    .single_line_comment  = "#",
    .highlight_strings    = true,
    .highlight_characters = true,
    .highlight_numbers    = true,
    .keywords             = dockerfile_keywords,
    .keyword_count        = (int)(sizeof(dockerfile_keywords) / sizeof(dockerfile_keywords[0])),
    .highlight_line       = dockerfile_highlight_line,
};

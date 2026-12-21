const char *const ruby_extensions[] = {
    ".rb",
};

const char *const ruby_filenames[] = {
    "Gemfile",
    "Rakefile",
};

const char *const ruby_interpreters[] = {
    "ruby",
};

const char *const ruby_keywords[] = {
    "BEGIN",
    "END",
    "alias",
    "and",
    "attr_accessor",
    "attr_reader",
    "attr_writer",
    "begin",
    "break",
    "case",
    "class",
    "def",
    "do",
    "else",
    "elsif",
    "end",
    "ensure",
    "extend",
    "false",
    "for",
    "if",
    "in",
    "include",
    "lambda",
    "module",
    "next",
    "nil",
    "not",
    "or",
    "private",
    "proc",
    "protected",
    "public",
    "raise",
    "redo",
    "require",
    "require_relative",
    "rescue",
    "retry",
    "return",
    "self",
    "super",
    "then",
    "true",
    "undef",
    "unless",
    "until",
    "when",
    "while",
    "yield",
};

const char *const ruby_types[] = {
    "Array",
    "Float",
    "Hash",
    "Integer",
    "Module",
    "Numeric",
    "Object",
    "Proc",
    "Range",
    "Regexp",
    "Set",
    "String",
    "Struct",
    "Symbol",
    "Time",
};

bool is_ruby_block_marker_line(String line, const char *marker) {
    int marker_length = (int)strlen(marker);

    if (line.count < marker_length)                            return false;
    if (memcmp(line.data, marker, (size_t)marker_length) != 0) return false;

    return line.count == marker_length || is_ascii_space((char)line.data[marker_length]);
}

Syntax_Line_State ruby_highlight_line(const Syntax_Definition *syntax, String line, Syntax_Line_State state, u8 *output_tokens) {
    if (state.kind == SYNTAX_STATE_MULTILINE_COMMENT) {
        fill_syntax_tokens(output_tokens, 0, line.count, SYNTAX_TOKEN_COMMENT);

        if (is_ruby_block_marker_line(line, "=end")) {
            state.kind = SYNTAX_STATE_NORMAL;
        }

        return state;
    }

    if (is_ruby_block_marker_line(line, "=begin")) {
        fill_syntax_tokens(output_tokens, 0, line.count, SYNTAX_TOKEN_COMMENT);

        state.kind = SYNTAX_STATE_MULTILINE_COMMENT;

        return state;
    }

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

        bool previous_was_identifier = (index > 0 && is_syntax_identifier_character(line.data[index - 1]));

        if (!previous_was_identifier && byte == ':' && (index == 0 || line.data[index - 1] != ':') && index + 1 < line.count && is_syntax_identifier_start(line.data[index + 1])) {
            int symbol_start = index;

            index += 1;

            while (index < line.count && is_syntax_identifier_character(line.data[index])) {
                index += 1;
            }

            fill_syntax_tokens(output_tokens, symbol_start, index - symbol_start, SYNTAX_TOKEN_PREPROCESSOR);

            continue;
        }

        if (!previous_was_identifier && (byte == '@' || byte == '$')) {
            int scan = index + 1;

            if (byte == '@' && scan < line.count && line.data[scan] == '@') {
                scan += 1;
            }

            if (scan < line.count && is_syntax_identifier_start(line.data[scan])) {
                int variable_start = index;

                index = scan + 1;

                while (index < line.count && is_syntax_identifier_character(line.data[index])) {
                    index += 1;
                }

                fill_syntax_tokens(output_tokens, variable_start, index - variable_start, SYNTAX_TOKEN_PREPROCESSOR);

                continue;
            }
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
                syntax_highlight_word(syntax, word, word_start, false, output_tokens);
            }

            continue;
        }

        index += 1;
    }

    return state;
}

const Syntax_Definition ruby_syntax_definition = {
    .name                 = "Ruby",
    .extensions           = ruby_extensions,
    .extension_count      = (int)(sizeof(ruby_extensions) / sizeof(ruby_extensions[0])),
    .filenames            = ruby_filenames,
    .filename_count       = (int)(sizeof(ruby_filenames) / sizeof(ruby_filenames[0])),
    .interpreters         = ruby_interpreters,
    .interpreter_count    = (int)(sizeof(ruby_interpreters) / sizeof(ruby_interpreters[0])),
    .single_line_comment  = "#",
    .highlight_strings    = true,
    .highlight_characters = true,
    .highlight_numbers    = true,
    .keywords             = ruby_keywords,
    .keyword_count        = (int)(sizeof(ruby_keywords) / sizeof(ruby_keywords[0])),
    .types                = ruby_types,
    .type_count           = (int)(sizeof(ruby_types) / sizeof(ruby_types[0])),
    .highlight_line       = ruby_highlight_line,
};

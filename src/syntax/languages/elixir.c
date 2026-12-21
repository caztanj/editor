const char *const elixir_extensions[] = {
    ".ex",
    ".exs",
};

const char *const elixir_interpreters[] = {
    "elixir",
};

const char *const elixir_keywords[] = {
    "after",
    "and",
    "case",
    "catch",
    "cond",
    "def",
    "defdelegate",
    "defexception",
    "defguard",
    "defguardp",
    "defimpl",
    "defmacro",
    "defmacrop",
    "defmodule",
    "defoverridable",
    "defp",
    "defprotocol",
    "defstruct",
    "do",
    "else",
    "end",
    "false",
    "fn",
    "for",
    "if",
    "in",
    "nil",
    "not",
    "or",
    "quote",
    "raise",
    "receive",
    "require",
    "rescue",
    "true",
    "try",
    "unless",
    "unquote",
    "use",
    "when",
    "with",
};

const char *const elixir_types[] = {
    "Atom",
    "Enum",
    "File",
    "GenServer",
    "IO",
    "Keyword",
    "List",
    "Map",
    "MapSet",
    "Module",
    "Process",
    "Range",
    "Regex",
    "Stream",
    "String",
    "Struct",
    "Supervisor",
    "System",
    "Task",
    "Tuple",
};

Syntax_Line_State elixir_highlight_line(const Syntax_Definition *syntax, String line, Syntax_Line_State state, u8 *output_tokens) {
    int index = 0;

    while (index < line.count) {
        if (state.kind == SYNTAX_STATE_MULTILINE_STRING) {
            const char *closing = (state.delimiter == '"') ? "\"\"\"" : "'''";

            if (line.data[index] == '\\') {
                int step = (index + 1 < line.count) ? 2 : 1;

                fill_syntax_tokens(output_tokens, index, step, SYNTAX_TOKEN_STRING);

                index += step;
            } else if (line_matches_at(line, index, closing)) {
                fill_syntax_tokens(output_tokens, index, 3, SYNTAX_TOKEN_STRING);

                index += 3;

                state.kind       = SYNTAX_STATE_NORMAL;
                state.delimiter  = 0;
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

            state.kind       = SYNTAX_STATE_MULTILINE_STRING;
            state.delimiter  = '"';

            continue;
        }

        if (line_matches_at(line, index, "'''")) {
            fill_syntax_tokens(output_tokens, index, 3, SYNTAX_TOKEN_STRING);

            index += 3;

            state.kind       = SYNTAX_STATE_MULTILINE_STRING;
            state.delimiter  = '\'';

            continue;
        }

        if (byte == '"' || byte == '\'') {
            index = syntax_scan_quoted_string(line, index, output_tokens);
            continue;
        }

        bool previous_was_identifier = (index > 0 && is_syntax_identifier_character(line.data[index - 1]));

        if (!previous_was_identifier && byte == ':' && (index == 0 || line.data[index - 1] != ':') && index + 1 < line.count && is_syntax_identifier_start(line.data[index + 1])) {
            int atom_start = index;

            index += 1;

            while (index < line.count && is_syntax_identifier_character(line.data[index])) {
                index += 1;
            }

            fill_syntax_tokens(output_tokens, atom_start, index - atom_start, SYNTAX_TOKEN_PREPROCESSOR);

            continue;
        }

        if (!previous_was_identifier && byte == '@' && index + 1 < line.count && is_syntax_identifier_start(line.data[index + 1])) {
            int attribute_start = index;

            index += 1;

            while (index < line.count && is_syntax_identifier_character(line.data[index])) {
                index += 1;
            }

            fill_syntax_tokens(output_tokens, attribute_start, index - attribute_start, SYNTAX_TOKEN_PREPROCESSOR);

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
                syntax_highlight_word(syntax, word, word_start, false, output_tokens);
            }

            continue;
        }

        index += 1;
    }

    return state;
}

const Syntax_Definition elixir_syntax_definition = {
    .name                 = "Elixir",
    .extensions           = elixir_extensions,
    .extension_count      = (int)(sizeof(elixir_extensions) / sizeof(elixir_extensions[0])),
    .interpreters         = elixir_interpreters,
    .interpreter_count    = (int)(sizeof(elixir_interpreters) / sizeof(elixir_interpreters[0])),
    .single_line_comment  = "#",
    .highlight_strings    = true,
    .highlight_characters = true,
    .highlight_numbers    = true,
    .keywords             = elixir_keywords,
    .keyword_count        = (int)(sizeof(elixir_keywords) / sizeof(elixir_keywords[0])),
    .types                = elixir_types,
    .type_count           = (int)(sizeof(elixir_types) / sizeof(elixir_types[0])),
    .highlight_line       = elixir_highlight_line,
};

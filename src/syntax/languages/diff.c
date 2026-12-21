const char *const diff_extensions[] = {
    ".diff",
    ".patch",
};

Syntax_Line_State diff_highlight_line(const Syntax_Definition *syntax, String line, Syntax_Line_State state, u8 *output_tokens) {
    UNUSED(syntax);

    if (line.count == 0) {
        return state;
    }

    if (line_matches_at(line, 0, "+++ ") || line_matches_at(line, 0, "--- ") || line_matches_at(line, 0, "diff ") || line_matches_at(line, 0, "index ")) {
        fill_syntax_tokens(output_tokens, 0, line.count, SYNTAX_TOKEN_PREPROCESSOR);
        return state;
    }

    if (line_matches_at(line, 0, "@@")) {
        fill_syntax_tokens(output_tokens, 0, line.count, SYNTAX_TOKEN_TYPE);
        return state;
    }

    if (line.data[0] == '+') {
        fill_syntax_tokens(output_tokens, 0, line.count, SYNTAX_TOKEN_STRING);
        return state;
    }

    if (line.data[0] == '-') {
        fill_syntax_tokens(output_tokens, 0, line.count, SYNTAX_TOKEN_KEYWORD);
        return state;
    }

    return state;
}

const Syntax_Definition diff_syntax_definition = {
    .name            = "Diff",
    .extensions      = diff_extensions,
    .extension_count = (int)(sizeof(diff_extensions) / sizeof(diff_extensions[0])),
    .highlight_line  = diff_highlight_line,
};

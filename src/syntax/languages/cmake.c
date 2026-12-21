const char *const cmake_extensions[] = {
    ".cmake",
};

const char *const cmake_filenames[] = {
    "CMakeLists.txt",
};

const char *const cmake_keywords[] = {
    "add_custom_command",
    "add_custom_target",
    "add_definitions",
    "add_dependencies",
    "add_executable",
    "add_library",
    "add_subdirectory",
    "add_test",
    "break",
    "cmake_minimum_required",
    "cmake_policy",
    "configure_file",
    "continue",
    "else",
    "elseif",
    "enable_testing",
    "endforeach",
    "endfunction",
    "endif",
    "endmacro",
    "endwhile",
    "execute_process",
    "file",
    "find_library",
    "find_package",
    "find_path",
    "find_program",
    "foreach",
    "function",
    "get_filename_component",
    "if",
    "include",
    "include_directories",
    "install",
    "list",
    "macro",
    "mark_as_advanced",
    "math",
    "message",
    "option",
    "project",
    "return",
    "set",
    "set_property",
    "set_target_properties",
    "string",
    "target_compile_definitions",
    "target_compile_features",
    "target_compile_options",
    "target_include_directories",
    "target_link_directories",
    "target_link_libraries",
    "target_sources",
    "unset",
    "while",
};

const char *const cmake_types[] = {
    "and",
    "cache",
    "defined",
    "exists",
    "false",
    "force",
    "interface",
    "matches",
    "not",
    "object",
    "off",
    "on",
    "or",
    "parent_scope",
    "private",
    "public",
    "required",
    "shared",
    "static",
    "strequal",
    "target",
    "true",
};

Syntax_Line_State cmake_highlight_line(const Syntax_Definition *syntax, String line, Syntax_Line_State state, u8 *output_tokens) {
    int index = 0;

    while (index < line.count) {
        u8 byte = line.data[index];

        if (byte == '#') {
            fill_syntax_tokens(output_tokens, index, line.count - index, SYNTAX_TOKEN_COMMENT);
            break;
        }

        if (byte == '"') {
            index = syntax_scan_quoted_string(line, index, output_tokens);
            continue;
        }

        if (line_matches_at(line, index, "${") || line_matches_at(line, index, "$ENV{")) {
            int variable_start = index;

            index += (line.data[index + 1] == '{') ? 2 : 5;

            while (index < line.count && line.data[index] != '}') {
                index += 1;
            }

            if (index < line.count && line.data[index] == '}') {
                index += 1;
            }

            fill_syntax_tokens(output_tokens, variable_start, index - variable_start, SYNTAX_TOKEN_PREPROCESSOR);

            continue;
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

const Syntax_Definition cmake_syntax_definition = {
    .name                = "CMake",
    .extensions          = cmake_extensions,
    .extension_count     = (int)(sizeof(cmake_extensions) / sizeof(cmake_extensions[0])),
    .filenames           = cmake_filenames,
    .filename_count      = (int)(sizeof(cmake_filenames) / sizeof(cmake_filenames[0])),
    .single_line_comment = "#",
    .highlight_strings   = true,
    .highlight_numbers   = true,
    .keywords            = cmake_keywords,
    .keyword_count       = (int)(sizeof(cmake_keywords) / sizeof(cmake_keywords[0])),
    .types               = cmake_types,
    .type_count          = (int)(sizeof(cmake_types) / sizeof(cmake_types[0])),
    .highlight_line      = cmake_highlight_line,
};

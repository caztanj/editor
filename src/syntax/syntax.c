typedef enum {
    SYNTAX_TOKEN_NORMAL = 0,
    SYNTAX_TOKEN_COMMENT,
    SYNTAX_TOKEN_STRING,
    SYNTAX_TOKEN_NUMBER,
    SYNTAX_TOKEN_KEYWORD,
    SYNTAX_TOKEN_TYPE,
    SYNTAX_TOKEN_PREPROCESSOR,
} Syntax_Token;

typedef struct syntax_definition Syntax_Definition;

typedef Syntax_Line_State (*Syntax_Highlight_Line_Procedure)(const Syntax_Definition *syntax, String line, Syntax_Line_State state, u8 *output_tokens);

struct syntax_definition {
    const char *name;
    const char *const *extensions;
    const char *const *filenames;
    const char *const *interpreters;
    const char *single_line_comment;
    const char *multiline_comment_start;
    const char *multiline_comment_end;
    const char *const *keywords;
    const char *const *types;
    Syntax_Highlight_Line_Procedure highlight_line;
    int extension_count;
    int filename_count;
    int interpreter_count;
    int keyword_count;
    int type_count;
    bool nested_multiline_comments;
    char preprocessor_prefix;
    bool highlight_strings;
    bool highlight_characters;
    bool highlight_numbers;
    bool disable_single_line_comment_for_css;
};

bool is_syntax_digit(u8 byte) {
    return byte >= '0' && byte <= '9';
}

bool is_syntax_hex_digit(u8 byte) {
    return (byte >= '0' && byte <= '9') || (byte >= 'a' && byte <= 'f') || (byte >= 'A' && byte <= 'F');
}

bool is_syntax_identifier_start(u8 byte) {
    return (byte >= 'a' && byte <= 'z') || (byte >= 'A' && byte <= 'Z') || byte == '_';
}

bool is_syntax_identifier_character(u8 byte) {
    return is_syntax_identifier_start(byte) || is_syntax_digit(byte);
}

bool cstring_matches_slice(String slice_text, const char *cstring) {
    int length = (int)strlen(cstring);

    if (slice_text.count != length) return false;

    return memcmp(slice_text.data, cstring, (size_t)length) == 0;
}

bool cstring_matches_slice_case_insensitive(String slice_text, const char *cstring) {
    int length = (int)strlen(cstring);

    if (slice_text.count != length) return false;

    for (int i = 0; i < length; i++) {
        if (ascii_to_lower((char)slice_text.data[i]) != ascii_to_lower(cstring[i])) {
            return false;
        }
    }

    return true;
}

bool line_matches_at_with_length(String line, int index, const char *pattern, int pattern_length) {
    if (!pattern || pattern_length <= 0) return false;
    if (index + pattern_length > line.count) return false;
    if (line.data[index] != (u8)pattern[0]) return false;
    if (pattern_length == 1) return true;

    return memcmp(line.data + index, pattern, (size_t)pattern_length) == 0;
}

bool line_matches_at(String line, int index, const char *pattern) {
    if (!pattern || pattern[0] == '\0' || index >= line.count) return false;
    if (line.data[index] != (u8)pattern[0]) return false;

    int pattern_length = (int)strlen(pattern);

    if (index + pattern_length > line.count) return false;
    if (pattern_length == 1) return true;

    return memcmp(line.data + index, pattern, (size_t)pattern_length) == 0;
}

int compare_slice_to_cstring(String slice_text, const char *cstring) {
    int cstring_length = (int)strlen(cstring);
    int common_length  = MIN(slice_text.count, cstring_length);

    if (common_length > 0) {
        int difference = memcmp(slice_text.data, cstring, (size_t)common_length);
        if (difference != 0) return difference;
    }

    if (slice_text.count < cstring_length) return -1;
    if (slice_text.count > cstring_length) return 1;

    return 0;
}

bool syntax_list_contains(const char *const *words, int word_count, String candidate) {
    if (!words || word_count <= 0) return false;

    int low  = 0;
    int high = word_count - 1;

    while (low <= high) {
        int middle     = low + (high - low) / 2;
        int comparison = compare_slice_to_cstring(candidate, words[middle]);

        if (comparison == 0) return true;

        if (comparison < 0) {
            high = middle - 1;
        } else {
            low = middle + 1;
        }
    }

    return false;
}

int compare_slice_to_cstring_case_insensitive(String slice_text, const char *cstring) {
    int cstring_length = (int)strlen(cstring);
    int common_length  = MIN(slice_text.count, cstring_length);

    for (int i = 0; i < common_length; i++) {
        char left  = ascii_to_lower((char)slice_text.data[i]);
        char right = ascii_to_lower(cstring[i]);

        if (left != right) {
            return (left < right) ? -1 : 1;
        }
    }

    if (slice_text.count < cstring_length) return -1;
    if (slice_text.count > cstring_length) return 1;

    return 0;
}

bool syntax_list_contains_case_insensitive(const char *const *words, int word_count, String candidate) {
    if (!words || word_count <= 0) return false;

    int low  = 0;
    int high = word_count - 1;

    while (low <= high) {
        int middle     = low + (high - low) / 2;
        int comparison = compare_slice_to_cstring_case_insensitive(candidate, words[middle]);

        if (comparison == 0) return true;

        if (comparison < 0) {
            high = middle - 1;
        } else {
            low = middle + 1;
        }
    }

    return false;
}

void fill_syntax_tokens(u8 *output_tokens, int start_index, int count, Syntax_Token token) {
    if (!output_tokens || count <= 0) return;
    memset(output_tokens + start_index, (int)token, (size_t)count);
}

int syntax_scan_quoted_string(String line, int start_index, u8 *output_tokens) {
    u8 quote  = line.data[start_index];
    int index = start_index + 1;

    while (index < line.count) {
        if (line.data[index] == '\\' && index + 1 < line.count) {
            index += 2;
            continue;
        }

        if (line.data[index] == quote) {
            index += 1;
            break;
        }

        index += 1;
    }

    fill_syntax_tokens(output_tokens, start_index, index - start_index, SYNTAX_TOKEN_STRING);

    return index;
}

int syntax_scan_number(String line, int start_index, u8 *output_tokens) {
    u8 byte   = line.data[start_index];
    int index = start_index;

    if (byte == '0' && index + 1 < line.count && (line.data[index + 1] == 'x' || line.data[index + 1] == 'X')) {
        index += 2;

        while (index < line.count && (is_syntax_hex_digit(line.data[index]) || line.data[index] == '_')) {
            index += 1;
        }
    } else if (byte == '0' && index + 1 < line.count && (line.data[index + 1] == 'b' || line.data[index + 1] == 'B')) {
        index += 2;

        while (index < line.count && (line.data[index] == '0' || line.data[index] == '1' || line.data[index] == '_')) {
            index += 1;
        }
    } else if (byte == '0' && index + 1 < line.count && (line.data[index + 1] == 'o' || line.data[index + 1] == 'O')) {
        index += 2;

        while (index < line.count && ((line.data[index] >= '0' && line.data[index] <= '7') || line.data[index] == '_')) {
            index += 1;
        }
    } else {
        while (index < line.count && (is_syntax_digit(line.data[index]) || line.data[index] == '.' || line.data[index] == '_')) {
            index += 1;
        }

        if (index < line.count && (line.data[index] == 'e' || line.data[index] == 'E')) {
            index += 1;

            if (index < line.count && (line.data[index] == '+' || line.data[index] == '-')) {
                index += 1;
            }

            while (index < line.count && (is_syntax_digit(line.data[index]) || line.data[index] == '_')) {
                index += 1;
            }
        }
    }

    while (index < line.count && is_syntax_identifier_character(line.data[index])) {
        index += 1;
    }

    fill_syntax_tokens(output_tokens, start_index, index - start_index, SYNTAX_TOKEN_NUMBER);

    return index;
}

Syntax_Line_State syntax_highlight_generic_line_from(const Syntax_Definition *syntax, String line, int start_index, Syntax_Line_State state, u8 *output_tokens) {
    int single_line_comment_length     = syntax->single_line_comment ? (int)strlen(syntax->single_line_comment) : 0;
    int multiline_comment_start_length = syntax->multiline_comment_start ? (int)strlen(syntax->multiline_comment_start) : 0;
    int multiline_comment_end_length   = syntax->multiline_comment_end ? (int)strlen(syntax->multiline_comment_end) : 0;

    int index = start_index;

    if (index == 0 && state.kind == SYNTAX_STATE_NORMAL && syntax->preprocessor_prefix != '\0') {
        int first_non_space = 0;

        while (first_non_space < line.count && (line.data[first_non_space] == ' ' || line.data[first_non_space] == '\t')) {
            first_non_space += 1;
        }

        if (first_non_space < line.count && (char)line.data[first_non_space] == syntax->preprocessor_prefix) {
            int directive_start = first_non_space;
            int directive_end   = directive_start + 1;

            while (directive_end < line.count && (line.data[directive_end] == ' ' || line.data[directive_end] == '\t')) {
                directive_end += 1;
            }

            while (directive_end < line.count && is_syntax_identifier_character(line.data[directive_end])) {
                directive_end += 1;
            }

            fill_syntax_tokens(output_tokens, directive_start, directive_end - directive_start, SYNTAX_TOKEN_PREPROCESSOR);

            index = directive_end;
        }
    }

    while (index < line.count) {
        if (state.kind == SYNTAX_STATE_MULTILINE_COMMENT) {
            if (syntax->nested_multiline_comments && multiline_comment_start_length > 0 && line_matches_at_with_length(line, index, syntax->multiline_comment_start, multiline_comment_start_length)) {
                fill_syntax_tokens(output_tokens, index, multiline_comment_start_length, SYNTAX_TOKEN_COMMENT);

                index += multiline_comment_start_length;

                if (state.depth < UINT8_MAX) {
                    state.depth += 1;
                }
            } else if (multiline_comment_end_length > 0 && line_matches_at_with_length(line, index, syntax->multiline_comment_end, multiline_comment_end_length)) {
                fill_syntax_tokens(output_tokens, index, multiline_comment_end_length, SYNTAX_TOKEN_COMMENT);

                index += multiline_comment_end_length;

                if (state.depth > 1) {
                    state.depth -= 1;
                } else {
                    state.kind  = SYNTAX_STATE_NORMAL;
                    state.depth = 0;
                }
            } else {
                fill_syntax_tokens(output_tokens, index, 1, SYNTAX_TOKEN_COMMENT);
                index += 1;
            }

            continue;
        }

        if (single_line_comment_length > 0 && line_matches_at_with_length(line, index, syntax->single_line_comment, single_line_comment_length)) {
            fill_syntax_tokens(output_tokens, index, line.count - index, SYNTAX_TOKEN_COMMENT);
            break;
        }

        if (multiline_comment_start_length > 0 && line_matches_at_with_length(line, index, syntax->multiline_comment_start, multiline_comment_start_length)) {
            fill_syntax_tokens(output_tokens, index, multiline_comment_start_length, SYNTAX_TOKEN_COMMENT);

            index += multiline_comment_start_length;

            state.kind  = SYNTAX_STATE_MULTILINE_COMMENT;
            state.depth = 1;

            continue;
        }

        u8 byte = line.data[index];

        if ((syntax->highlight_strings && byte == '"') || (syntax->highlight_characters && byte == '\'')) {
            index = syntax_scan_quoted_string(line, index, output_tokens);
            continue;
        }

        bool previous_was_identifier = (index > 0 && is_syntax_identifier_character(line.data[index - 1]));

        if (syntax->highlight_numbers && !previous_was_identifier && (is_syntax_digit(byte) || (byte == '.' && index + 1 < line.count && is_syntax_digit(line.data[index + 1])))) {
            index = syntax_scan_number(line, index, output_tokens);
            continue;
        }

        if (is_syntax_identifier_start(byte)) {
            int word_start = index;

            index += 1;

            while (index < line.count && is_syntax_identifier_character(line.data[index])) {
                index += 1;
            }

            String word = slice(line, word_start, index - word_start);

            if (syntax_list_contains(syntax->keywords, syntax->keyword_count, word)) {
                fill_syntax_tokens(output_tokens, word_start, index - word_start, SYNTAX_TOKEN_KEYWORD);
            } else if (syntax_list_contains(syntax->types, syntax->type_count, word)) {
                fill_syntax_tokens(output_tokens, word_start, index - word_start, SYNTAX_TOKEN_TYPE);
            }

            continue;
        }

        index += 1;
    }

    return state;
}

Syntax_Line_State syntax_highlight_generic_line(const Syntax_Definition *syntax, String line, Syntax_Line_State state, u8 *output_tokens) {
    return syntax_highlight_generic_line_from(syntax, line, 0, state, output_tokens);
}

void syntax_highlight_word(const Syntax_Definition *syntax, String word, int word_start, bool case_insensitive, u8 *output_tokens) {
    bool is_keyword = case_insensitive ? syntax_list_contains_case_insensitive(syntax->keywords, syntax->keyword_count, word) : syntax_list_contains(syntax->keywords, syntax->keyword_count, word);

    if (is_keyword) {
        fill_syntax_tokens(output_tokens, word_start, word.count, SYNTAX_TOKEN_KEYWORD);
        return;
    }

    bool is_type = case_insensitive ? syntax_list_contains_case_insensitive(syntax->types, syntax->type_count, word) : syntax_list_contains(syntax->types, syntax->type_count, word);

    if (is_type) {
        fill_syntax_tokens(output_tokens, word_start, word.count, SYNTAX_TOKEN_TYPE);
    }
}

#include "languages/assembly.c"
#include "languages/c.c"
#include "languages/cmake.c"
#include "languages/cpp.c"
#include "languages/csharp.c"
#include "languages/css.c"
#include "languages/dart.c"
#include "languages/diff.c"
#include "languages/dockerfile.c"
#include "languages/elixir.c"
#include "languages/glsl.c"
#include "languages/go.c"
#include "languages/graphql.c"
#include "languages/haskell.c"
#include "languages/hcl.c"
#include "languages/hlsl.c"
#include "languages/html.c"
#include "languages/ini.c"
#include "languages/jai.c"
#include "languages/java.c"
#include "languages/javascript.c"
#include "languages/json.c"
#include "languages/kotlin.c"
#include "languages/lua.c"
#include "languages/makefile.c"
#include "languages/markdown.c"
#include "languages/metal.c"
#include "languages/objc.c"
#include "languages/ocaml.c"
#include "languages/odin.c"
#include "languages/php.c"
#include "languages/protobuf.c"
#include "languages/python.c"
#include "languages/ruby.c"
#include "languages/rust.c"
#include "languages/shell.c"
#include "languages/sql.c"
#include "languages/swift.c"
#include "languages/toml.c"
#include "languages/typescript.c"
#include "languages/wgsl.c"
#include "languages/yaml.c"
#include "languages/zig.c"

const Syntax_Definition *const syntax_definitions[] = {
    &assembly_syntax_definition,
    &c_syntax_definition,
    &cmake_syntax_definition,
    &cpp_syntax_definition,
    &csharp_syntax_definition,
    &css_syntax_definition,
    &dart_syntax_definition,
    &diff_syntax_definition,
    &dockerfile_syntax_definition,
    &elixir_syntax_definition,
    &glsl_syntax_definition,
    &go_syntax_definition,
    &graphql_syntax_definition,
    &haskell_syntax_definition,
    &hcl_syntax_definition,
    &hlsl_syntax_definition,
    &html_syntax_definition,
    &ini_syntax_definition,
    &jai_syntax_definition,
    &java_syntax_definition,
    &javascript_syntax_definition,
    &json_syntax_definition,
    &kotlin_syntax_definition,
    &lua_syntax_definition,
    &makefile_syntax_definition,
    &markdown_syntax_definition,
    &metal_syntax_definition,
    &objc_syntax_definition,
    &ocaml_syntax_definition,
    &odin_syntax_definition,
    &php_syntax_definition,
    &protobuf_syntax_definition,
    &python_syntax_definition,
    &ruby_syntax_definition,
    &rust_syntax_definition,
    &shell_syntax_definition,
    &sql_syntax_definition,
    &swift_syntax_definition,
    &toml_syntax_definition,
    &typescript_syntax_definition,
    &wgsl_syntax_definition,
    &yaml_syntax_definition,
    &zig_syntax_definition,
};

const int syntax_definition_count = (int)(sizeof(syntax_definitions) / sizeof(syntax_definitions[0]));

const Syntax_Definition *find_syntax_for_filename(String filename) {
    if (filename.count == 0) return NULL;

    int slash_index = -1;
    int dot_index   = -1;

    for (int i = filename.count - 1; i >= 0; i--) {
        if (filename.data[i] == '/') {
            slash_index = i;
            break;
        }

        if (dot_index == -1 && filename.data[i] == '.') {
            dot_index = i;
        }
    }

    String basename = slice(filename, slash_index + 1, filename.count - (slash_index + 1));

    if (basename.count > 0) {
        for (int i = 0; i < syntax_definition_count; i++) {
            const Syntax_Definition *syntax = syntax_definitions[i];

            for (int filename_index = 0; filename_index < syntax->filename_count; filename_index++) {
                if (cstring_matches_slice(basename, syntax->filenames[filename_index])) {
                    return syntax;
                }
            }
        }
    }

    if (dot_index == -1 || dot_index <= slash_index) return NULL;

    String extension = slice(filename, dot_index, filename.count - dot_index);

    for (int i = 0; i < syntax_definition_count; i++) {
        const Syntax_Definition *syntax = syntax_definitions[i];

        for (int extension_index = 0; extension_index < syntax->extension_count; extension_index++) {
            if (cstring_matches_slice_case_insensitive(extension, syntax->extensions[extension_index])) {
                return syntax;
            }
        }
    }

    return NULL;
}

String extract_shebang_interpreter(String first_line) {
    if (first_line.count < 2 || first_line.data[0] != '#' || first_line.data[1] != '!') {
        return (String) { 0 };
    }

    int index = 2;

    while (index < first_line.count && (first_line.data[index] == ' ' || first_line.data[index] == '\t')) {
        index += 1;
    }

    int token_start = index;

    while (index < first_line.count && !is_ascii_space((char)first_line.data[index])) {
        index += 1;
    }

    String command = slice(first_line, token_start, index - token_start);

    if (command.count == 0) return (String) { 0 };

    String interpreter = command;

    for (int i = command.count - 1; i >= 0; i--) {
        if (command.data[i] == '/') {
            interpreter = slice(command, i + 1, command.count - (i + 1));
            break;
        }
    }

    if (cstring_matches_slice(interpreter, "env")) {
        while (index < first_line.count) {
            while (index < first_line.count && (first_line.data[index] == ' ' || first_line.data[index] == '\t')) {
                index += 1;
            }

            if (index >= first_line.count || first_line.data[index] == '\r' || first_line.data[index] == '\n') {
                return (String) { 0 };
            }

            int next_start = index;

            while (index < first_line.count && !is_ascii_space((char)first_line.data[index])) {
                index += 1;
            }

            String argument = slice(first_line, next_start, index - next_start);

            if (argument.count > 0 && argument.data[0] == '-') {
                if (cstring_matches_slice(argument, "-S")) {
                    continue;
                }

                continue;
            }

            bool is_environment_assignment = false;

            for (int i = 0; i < argument.count; i++) {
                if (argument.data[i] == '=') {
                    is_environment_assignment = true;
                    break;
                }
            }

            if (is_environment_assignment) {
                continue;
            }

            interpreter = argument;

            for (int i = argument.count - 1; i >= 0; i--) {
                if (argument.data[i] == '/') {
                    interpreter = slice(argument, i + 1, argument.count - (i + 1));
                    break;
                }
            }

            return interpreter;
        }

        return (String) { 0 };
    }

    return interpreter;
}

const Syntax_Definition *match_syntax_interpreter_exact(String interpreter) {
    for (int i = 0; i < syntax_definition_count; i++) {
        const Syntax_Definition *syntax = syntax_definitions[i];

        for (int interpreter_index = 0; interpreter_index < syntax->interpreter_count; interpreter_index++) {
            if (cstring_matches_slice(interpreter, syntax->interpreters[interpreter_index])) {
                return syntax;
            }
        }
    }

    return NULL;
}

const Syntax_Definition *find_syntax_for_shebang(String first_line) {
    String interpreter = extract_shebang_interpreter(first_line);

    if (interpreter.count == 0) return NULL;

    const Syntax_Definition *exact_match = match_syntax_interpreter_exact(interpreter);

    if (exact_match != NULL) return exact_match;

    String candidate = interpreter;

    while (candidate.count > 0) {
        u8 last_byte = candidate.data[candidate.count - 1];

        if (last_byte >= '0' && last_byte <= '9') {
            candidate.count -= 1;

            const Syntax_Definition *trimmed_match = match_syntax_interpreter_exact(candidate);

            if (trimmed_match != NULL) return trimmed_match;
        } else if (last_byte == '.') {
            candidate.count -= 1;
        } else {
            break;
        }
    }

    return NULL;
}

const Syntax_Definition *find_syntax_for_buffer(Buffer *buffer) {
    if (!buffer) return NULL;

    if (buffer->syntax_override_active) {
        return buffer->override_syntax_definition;
    }

    if (buffer->syntax_detection_cached) {
        return buffer->detected_syntax_definition;
    }

    const Syntax_Definition *syntax = find_syntax_for_filename(buffer->filename);

    if (syntax == NULL && buffer->lines.count > 0) {
        syntax = find_syntax_for_shebang(buffer->lines.data[0]);
    }

    buffer->detected_syntax_definition = syntax;
    buffer->syntax_detection_cached    = true;

    return syntax;
}

int get_syntax_definition_count(void) {
    return syntax_definition_count;
}

const char *get_syntax_definition_name(int syntax_index) {
    if (syntax_index < 0 || syntax_index >= syntax_definition_count) return "";

    return syntax_definitions[syntax_index]->name;
}

void set_buffer_syntax_override(Buffer *buffer, int syntax_index) {
    if (!buffer) return;

    if (syntax_index == -1) {
        buffer->syntax_override_active     = false;
        buffer->override_syntax_definition = NULL;
        buffer->syntax_detection_cached    = false;
    } else if (syntax_index == -2) {
        buffer->syntax_override_active     = true;
        buffer->override_syntax_definition = NULL;
    } else if (syntax_index >= 0 && syntax_index < syntax_definition_count) {
        buffer->syntax_override_active     = true;
        buffer->override_syntax_definition = syntax_definitions[syntax_index];
    } else {
        return;
    }

    buffer->syntax_valid_line_count  = 0;
    buffer->syntax_dirty_start_line  = 0;
    buffer->syntax_dirty_end_line    = 0;
    buffer->syntax_has_dirty_range   = false;
    buffer->cached_syntax_definition = NULL;
}

const char *get_buffer_syntax_name(Buffer *buffer) {
    const Syntax_Definition *syntax = find_syntax_for_buffer(buffer);

    if (!syntax || !syntax->name || syntax->name[0] == '\0') {
        return "Plain Text";
    }

    return syntax->name;
}

bool get_buffer_comment_delimiters(Buffer *buffer, const char **output_single_line, const char **output_multiline_start, const char **output_multiline_end) {
    if (output_single_line) *output_single_line = NULL;
    if (output_multiline_start) *output_multiline_start = NULL;
    if (output_multiline_end) *output_multiline_end = NULL;

    const Syntax_Definition *syntax = find_syntax_for_buffer(buffer);

    if (!syntax) return false;

    const char *single_line     = (syntax->single_line_comment != NULL && syntax->single_line_comment[0] != '\0') ? syntax->single_line_comment : NULL;
    const char *multiline_start = (syntax->multiline_comment_start != NULL && syntax->multiline_comment_start[0] != '\0') ? syntax->multiline_comment_start : NULL;
    const char *multiline_end   = (syntax->multiline_comment_end != NULL && syntax->multiline_comment_end[0] != '\0') ? syntax->multiline_comment_end : NULL;

    if (!multiline_start || !multiline_end) {
        multiline_start = NULL;
        multiline_end   = NULL;
    }

    if (syntax->disable_single_line_comment_for_css && buffer->filename.count >= 4 && cstring_matches_slice_case_insensitive(slice(buffer->filename, buffer->filename.count - 4, 4), ".css")) {
        single_line = NULL;
    }

    if (!single_line && !multiline_start) {
        return false;
    }

    if (output_single_line) *output_single_line = single_line;
    if (output_multiline_start) *output_multiline_start = multiline_start;
    if (output_multiline_end) *output_multiline_end = multiline_end;

    return true;
}

Syntax_Line_State syntax_highlight_line(const Syntax_Definition *syntax, String line, Syntax_Line_State state, u8 *output_tokens) {
    if (output_tokens && line.count > 0) {
        memset(output_tokens, SYNTAX_TOKEN_NORMAL, (size_t)line.count);
    }

    if (!syntax || line.count == 0) {
        return state;
    }

    if (syntax->highlight_line != NULL) {
        return syntax->highlight_line(syntax, line, state, output_tokens);
    }

    return syntax_highlight_generic_line(syntax, line, state, output_tokens);
}

bool syntax_line_states_equal(Syntax_Line_State left, Syntax_Line_State right) {
    return left.kind == right.kind && left.depth == right.depth && left.delimiter == right.delimiter && left.flags == right.flags;
}

Syntax_Line_State syntax_get_line_start_state(const Syntax_Definition *syntax, Buffer *buffer, int target_row) {
    if (!syntax || !buffer || target_row <= 0) {
        return (Syntax_Line_State) { 0 };
    }

    if (buffer->cached_syntax_definition != syntax) {
        buffer->cached_syntax_definition = syntax;
        buffer->syntax_valid_line_count  = 0;
        buffer->syntax_dirty_start_line  = 0;
        buffer->syntax_dirty_end_line    = 0;
        buffer->syntax_has_dirty_range   = false;
    }

    if (buffer->syntax_valid_line_count > buffer->lines.count) {
        buffer->syntax_valid_line_count = buffer->lines.count;
    }

    int limit = MIN(target_row, buffer->lines.count);

    if (limit <= 0) {
        return (Syntax_Line_State) { 0 };
    }

    if (buffer->syntax_has_dirty_range) {
        int relex_start = MIN(MAX(0, buffer->syntax_dirty_start_line), buffer->syntax_valid_line_count);

        if (relex_start < limit) {
            array_syntax_line_state_ensure_capacity(&buffer->syntax_line_states, limit);

            Syntax_Line_State state = (relex_start > 0) ? buffer->syntax_line_states.data[relex_start - 1] : (Syntax_Line_State) { 0 };
            bool converged          = false;

            for (int row = relex_start; row < limit; row++) {
                Syntax_Line_State new_state = syntax_highlight_line(syntax, buffer->lines.data[row], state, NULL);

                if (row > buffer->syntax_dirty_end_line && row < buffer->syntax_valid_line_count) {
                    if (syntax_line_states_equal(new_state, buffer->syntax_line_states.data[row])) {
                        buffer->syntax_has_dirty_range = false;
                        converged                      = true;
                        break;
                    }
                }

                buffer->syntax_line_states.data[row] = new_state;
                state                                = new_state;
            }

            if (limit > buffer->syntax_valid_line_count && !converged) {
                buffer->syntax_valid_line_count  = limit;
                buffer->syntax_line_states.count = MAX(buffer->syntax_line_states.count, limit);
            }

            if (!converged) {
                if (limit > buffer->syntax_dirty_end_line && limit >= buffer->syntax_valid_line_count) {
                    buffer->syntax_has_dirty_range = false;
                } else {
                    buffer->syntax_dirty_start_line = limit;
                }
            }
        }
    } else if (limit > buffer->syntax_valid_line_count) {
        array_syntax_line_state_ensure_capacity(&buffer->syntax_line_states, limit);

        Syntax_Line_State state = (buffer->syntax_valid_line_count > 0) ? buffer->syntax_line_states.data[buffer->syntax_valid_line_count - 1] : (Syntax_Line_State) { 0 };

        for (int row = buffer->syntax_valid_line_count; row < limit; row++) {
            state = syntax_highlight_line(syntax, buffer->lines.data[row], state, NULL);
            buffer->syntax_line_states.data[row] = state;
        }

        buffer->syntax_valid_line_count  = limit;
        buffer->syntax_line_states.count = MAX(buffer->syntax_line_states.count, limit);
    }

    return buffer->syntax_line_states.data[limit - 1];
}

bool is_bracket_character(u8 byte, u8 *output_partner, bool *output_is_opening) {
    switch (byte) {
        case '(':
            if (output_partner) *output_partner       = ')';
            if (output_is_opening) *output_is_opening = true;
            return true;

        case ')':
            if (output_partner) *output_partner       = '(';
            if (output_is_opening) *output_is_opening = false;
            return true;

        case '[':
            if (output_partner) *output_partner       = ']';
            if (output_is_opening) *output_is_opening = true;
            return true;

        case ']':
            if (output_partner) *output_partner       = '[';
            if (output_is_opening) *output_is_opening = false;
            return true;

        case '{':
            if (output_partner) *output_partner       = '}';
            if (output_is_opening) *output_is_opening = true;
            return true;

        case '}':
            if (output_partner) *output_partner       = '{';
            if (output_is_opening) *output_is_opening = false;
            return true;

        default:
            return false;
    }
}

bool syntax_token_blocks_bracket(u8 token) {
    return token == SYNTAX_TOKEN_COMMENT || token == SYNTAX_TOKEN_STRING;
}

u8 *ensure_bracket_token_buffer(int required_length, u8 *stack_buffer, int stack_capacity, u8 **heap_buffer, int *heap_capacity) {
    if (required_length <= stack_capacity) {
        return stack_buffer;
    }

    if (required_length > *heap_capacity) {
        u8 *resized = memory_resize(default_allocator, *heap_buffer, (s64)(*heap_capacity), (s64)required_length);

        *heap_buffer   = resized;
        *heap_capacity = required_length;
    }

    return *heap_buffer;
}

bool find_matching_bracket_for_position(Buffer *buffer, int cursor_x, int cursor_y, int maximum_lines_scanned, int *output_source_x, int *output_source_y, int *output_match_x, int *output_match_y) {
    if (!buffer || buffer->lines.count <= 0) return false;

    int clamped_y      = MIN(MAX(0, cursor_y), buffer->lines.count - 1);
    String source_line = buffer->lines.data[clamped_y];
    int clamped_x      = MIN(MAX(0, cursor_x), source_line.count);

    const Syntax_Definition *syntax = find_syntax_for_buffer(buffer);
    u8 stack_tokens[512];
    u8 *heap_tokens    = NULL;
    int heap_capacity  = 0;
    u8 *tokens         = NULL;

    Syntax_Line_State source_line_state = { 0 };
    Syntax_Line_State next_line_state   = { 0 };

    if (syntax != NULL) {
        source_line_state = syntax_get_line_start_state(syntax, buffer, clamped_y);

        if (source_line.count > 0) {
            tokens = ensure_bracket_token_buffer(source_line.count, stack_tokens, (int)sizeof(stack_tokens), &heap_tokens, &heap_capacity);
        }

        next_line_state = syntax_highlight_line(syntax, source_line, source_line_state, tokens);
    }

    int source_x      = -1;
    u8 partner_byte   = 0;
    bool is_opening   = false;

    if (clamped_x < source_line.count) {
        if (is_bracket_character(source_line.data[clamped_x], &partner_byte, &is_opening) && (syntax == NULL || !syntax_token_blocks_bracket(tokens[clamped_x]))) {
            source_x = clamped_x;
        }
    }

    if (source_x < 0 && clamped_x > 0) {
        if (is_bracket_character(source_line.data[clamped_x - 1], &partner_byte, &is_opening) && (syntax == NULL || !syntax_token_blocks_bracket(tokens[clamped_x - 1]))) {
            source_x = clamped_x - 1;
        }
    }

    if (source_x < 0) {
        memory_free(default_allocator, heap_tokens);
        return false;
    }

    int source_y   = clamped_y;
    u8 source_byte = source_line.data[source_x];
    int depth      = 1;
    bool found     = false;
    int match_x    = 0;
    int match_y    = 0;

    if (is_opening) {
        for (int byte_index = source_x + 1; byte_index < source_line.count; byte_index++) {
            if (syntax != NULL && syntax_token_blocks_bracket(tokens[byte_index])) continue;

            u8 byte = source_line.data[byte_index];

            if (byte == source_byte) {
                depth += 1;
            } else if (byte == partner_byte) {
                depth -= 1;

                if (depth == 0) {
                    match_x = byte_index;
                    match_y = source_y;
                    found   = true;
                    break;
                }
            }
        }

        int maximum_row = (maximum_lines_scanned > 0) ? MIN(buffer->lines.count - 1, source_y + maximum_lines_scanned) : (buffer->lines.count - 1);

        for (int row = source_y + 1; row <= maximum_row && !found; row++) {
            String line = buffer->lines.data[row];

            if (syntax != NULL) {
                tokens          = (line.count > 0) ? ensure_bracket_token_buffer(line.count, stack_tokens, (int)sizeof(stack_tokens), &heap_tokens, &heap_capacity) : NULL;
                next_line_state = syntax_highlight_line(syntax, line, next_line_state, tokens);

                if (row == buffer->syntax_valid_line_count && !buffer->syntax_has_dirty_range) {
                    array_syntax_line_state_ensure_capacity(&buffer->syntax_line_states, row + 1);
                    buffer->syntax_line_states.data[row] = next_line_state;
                    buffer->syntax_valid_line_count      = row + 1;
                    buffer->syntax_line_states.count     = MAX(buffer->syntax_line_states.count, row + 1);
                }
            }

            for (int byte_index = 0; byte_index < line.count; byte_index++) {
                if (syntax != NULL && syntax_token_blocks_bracket(tokens[byte_index])) continue;

                u8 byte = line.data[byte_index];

                if (byte == source_byte) {
                    depth += 1;
                } else if (byte == partner_byte) {
                    depth -= 1;

                    if (depth == 0) {
                        match_x = byte_index;
                        match_y = row;
                        found   = true;
                        break;
                    }
                }
            }
        }
    } else {
        for (int byte_index = source_x - 1; byte_index >= 0; byte_index--) {
            if (syntax != NULL && syntax_token_blocks_bracket(tokens[byte_index])) continue;

            u8 byte = source_line.data[byte_index];

            if (byte == source_byte) {
                depth += 1;
            } else if (byte == partner_byte) {
                depth -= 1;

                if (depth == 0) {
                    match_x = byte_index;
                    match_y = source_y;
                    found   = true;
                    break;
                }
            }
        }

        int minimum_row = (maximum_lines_scanned > 0) ? MAX(0, source_y - maximum_lines_scanned) : 0;

        for (int row = source_y - 1; row >= minimum_row && !found; row--) {
            String line = buffer->lines.data[row];

            if (syntax != NULL) {
                Syntax_Line_State row_start_state = (row > 0 && row - 1 < buffer->syntax_valid_line_count) ? buffer->syntax_line_states.data[row - 1] : (Syntax_Line_State) { 0 };
                tokens                            = (line.count > 0) ? ensure_bracket_token_buffer(line.count, stack_tokens, (int)sizeof(stack_tokens), &heap_tokens, &heap_capacity) : NULL;

                (void)syntax_highlight_line(syntax, line, row_start_state, tokens);
            }

            for (int byte_index = line.count - 1; byte_index >= 0; byte_index--) {
                if (syntax != NULL && syntax_token_blocks_bracket(tokens[byte_index])) continue;

                u8 byte = line.data[byte_index];

                if (byte == source_byte) {
                    depth += 1;
                } else if (byte == partner_byte) {
                    depth -= 1;

                    if (depth == 0) {
                        match_x = byte_index;
                        match_y = row;
                        found   = true;
                        break;
                    }
                }
            }
        }
    }

    memory_free(default_allocator, heap_tokens);

    if (!found) return false;

    if (output_source_x) *output_source_x = source_x;
    if (output_source_y) *output_source_y = source_y;
    if (output_match_x)  *output_match_x  = match_x;
    if (output_match_y)  *output_match_y  = match_y;

    return true;
}

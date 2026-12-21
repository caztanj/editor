#define FUZZY_MAXIMUM_HIGHLIGHT_POSITIONS 128

typedef struct fuzzy_match_result {
    bool matched;
    int start;
    int length;
    int score;
} Fuzzy_Match_Result;

typedef struct fuzzy_match_positions {
    int byte_offsets[FUZZY_MAXIMUM_HIGHLIGHT_POSITIONS];
    int count;
} Fuzzy_Match_Positions;

void fuzzy_match_positions_add(Fuzzy_Match_Positions *positions, int byte_offset) {
    if (!positions || byte_offset < 0 || positions->count >= FUZZY_MAXIMUM_HIGHLIGHT_POSITIONS) return;

    for (int i = 0; i < positions->count; i++) {
        if (positions->byte_offsets[i] == byte_offset) return;
    }

    positions->byte_offsets[positions->count++] = byte_offset;
}

bool fuzzy_match_positions_contains(const Fuzzy_Match_Positions *positions, int byte_offset) {
    if (!positions) return false;

    for (int i = 0; i < positions->count; i++) {
        if (positions->byte_offsets[i] == byte_offset) return true;
    }

    return false;
}

bool is_fuzzy_word_separator_codepoint(u32 codepoint) {
    return codepoint == ' ' || codepoint == '\t' || codepoint == '_' || codepoint == '-' || codepoint == '.' || codepoint == '/' || codepoint == '\\' || codepoint == ':' || codepoint == '(' || codepoint == '[';
}

bool is_fuzzy_word_separator(u8 byte) {
    return is_fuzzy_word_separator_codepoint((u32)byte);
}

bool is_fuzzy_uppercase_codepoint(u32 codepoint) {
    return (codepoint >= 'A' && codepoint <= 'Z') ||
           (codepoint >= 0x00C0 && codepoint <= 0x00D6) ||
           (codepoint >= 0x00D8 && codepoint <= 0x00DE);
}

bool is_fuzzy_lowercase_codepoint(u32 codepoint) {
    return (codepoint >= 'a' && codepoint <= 'z') ||
           (codepoint >= 0x00E0 && codepoint <= 0x00F6) ||
           (codepoint >= 0x00F8 && codepoint <= 0x00FE);
}

bool is_fuzzy_digit_codepoint(u32 codepoint) {
    return codepoint >= '0' && codepoint <= '9';
}

u32 fold_fuzzy_codepoint_lower(u32 codepoint) {
    if (is_fuzzy_uppercase_codepoint(codepoint)) {
        return codepoint + 32;
    }

    return codepoint;
}

int fuzzy_ascii_bit_index(u8 byte) {
    if (byte >= 'A' && byte <= 'Z') return byte - 'A';
    if (byte >= 'a' && byte <= 'z') return byte - 'a';
    if (byte >= '0' && byte <= '9') return 26 + (byte - '0');
    if (byte == '/' || byte == '\\') return 36;
    if (byte == '.') return 37;
    if (byte == '_') return 38;
    if (byte == '-') return 39;
    if (byte == ':') return 40;
    if (byte == ' ') return 41;
    if (byte == '+') return 42;
    if (byte == '#') return 43;
    if (byte == '(') return 44;
    if (byte == ')') return 45;
    if (byte == '[') return 46;
    if (byte == ']') return 47;
    if (byte >= 0x80) return 63;

    return -1;
}

u64 compute_fuzzy_ascii_bitmask(const u8 *bytes, int length) {
    if (!bytes || length <= 0) return 0;

    u64 mask = 0;

    for (int i = 0; i < length; i++) {
        int bit = fuzzy_ascii_bit_index(bytes[i]);

        if (bit >= 0) {
            mask |= (1ULL << bit);
        }
    }

    return mask;
}

u64 compute_fuzzy_query_ascii_bitmask(String query) {
    if (!query.data || query.count <= 0) return 0;

    u64 mask = 0;

    for (int i = 0; i < query.count; i++) {
        u8 byte = query.data[i];

        if (byte == ' ' || byte == '\t') continue;

        int bit = fuzzy_ascii_bit_index(byte);

        if (bit >= 0) {
            mask |= (1ULL << bit);
        }
    }

    return mask;
}

int decode_fuzzy_codepoints(const u8 *bytes, int length, u32 *output_codepoints, int *output_byte_offsets, int maximum_codepoints) {
    String view = { .data = (u8 *)bytes, .count = length };
    int count   = 0;
    int index   = 0;

    while (index < length) {
        if (count >= maximum_codepoints) return -1;

        u8 byte = bytes[index];

        if (byte < 0x80) {
            output_codepoints[count]   = (u32)byte;
            output_byte_offsets[count] = index;
            count += 1;
            index += 1;
            continue;
        }

        int span = utf8_character_byte_count(view, index);

        if (span <= 0) {
            span = 1;
        }

        output_codepoints[count]   = utf8_decode_codepoint(view, index, span);
        output_byte_offsets[count] = index;
        count += 1;
        index += span;
    }

    return count;
}

int compute_fuzzy_codepoint_position_bonus(const u32 *codepoints, int index) {
    if (index == 0) return 32;

    u32 previous = codepoints[index - 1];
    u32 current  = codepoints[index];

    if (previous == '/' || previous == '\\')       return 28;
    if (is_fuzzy_word_separator_codepoint(previous)) return 24;

    if (is_fuzzy_lowercase_codepoint(previous) && is_fuzzy_uppercase_codepoint(current)) {
        return 20;
    }

    bool previous_is_digit = is_fuzzy_digit_codepoint(previous);
    bool current_is_digit  = is_fuzzy_digit_codepoint(current);

    if ((previous_is_digit && (is_fuzzy_lowercase_codepoint(current) || is_fuzzy_uppercase_codepoint(current))) ||
        (current_is_digit && (is_fuzzy_lowercase_codepoint(previous) || is_fuzzy_uppercase_codepoint(previous)))) {
        return 12;
    }

    return 0;
}

int compute_fuzzy_end_boundary_bonus(const u32 *codepoints, int codepoint_count, int index) {
    if (index == codepoint_count - 1) return 10;

    u32 next = codepoints[index + 1];

    if (next == '.')                             return 10;
    if (is_fuzzy_word_separator_codepoint(next)) return 6;

    if (is_fuzzy_lowercase_codepoint(codepoints[index]) && is_fuzzy_uppercase_codepoint(next)) {
        return 4;
    }

    return 0;
}

int compute_fuzzy_character_case_adjustment(u32 text_codepoint, u32 query_codepoint, bool smart_case_sensitive) {
    if (text_codepoint == query_codepoint) {
        return smart_case_sensitive ? 6 : 2;
    }

    if (smart_case_sensitive && is_fuzzy_uppercase_codepoint(query_codepoint)) {
        return -8;
    }

    return 0;
}

Fuzzy_Match_Result fuzzy_match_single_term_greedy(const u8 *text, int text_length, const u8 *query, int query_length, Fuzzy_Match_Positions *output_positions) {
    Fuzzy_Match_Result result = { 0 };
    String text_view          = { .data = (u8 *)text, .count = text_length };
    String query_view         = { .data = (u8 *)query, .count = query_length };

    bool smart_case_sensitive = false;

    for (int query_byte_index = 0; query_byte_index < query_length; ) {
        int query_span      = (query[query_byte_index] < 0x80) ? 1 : MAX(1, utf8_character_byte_count(query_view, query_byte_index));
        u32 query_codepoint = (query_span == 1 && query[query_byte_index] < 0x80) ? (u32)query[query_byte_index] : utf8_decode_codepoint(query_view, query_byte_index, query_span);

        if (is_fuzzy_uppercase_codepoint(query_codepoint)) {
            smart_case_sensitive = true;
            break;
        }

        query_byte_index += query_span;
    }

    int start                  = -1;
    int end_byte               = -1;
    int score                  = 0;
    int previous_match_index   = -1;
    int previous_codepoint     = -1;
    int text_codepoint_index   = 0;
    int query_byte_index       = 0;
    int consecutive_bonus      = 0;

    Fuzzy_Match_Positions local_positions = { 0 };

    for (int text_byte_index = 0; text_byte_index < text_length && query_byte_index < query_length; ) {
        int text_span      = (text[text_byte_index] < 0x80) ? 1 : MAX(1, utf8_character_byte_count(text_view, text_byte_index));
        u32 text_codepoint = (text_span == 1 && text[text_byte_index] < 0x80) ? (u32)text[text_byte_index] : utf8_decode_codepoint(text_view, text_byte_index, text_span);

        int query_span      = (query[query_byte_index] < 0x80) ? 1 : MAX(1, utf8_character_byte_count(query_view, query_byte_index));
        u32 query_codepoint = (query_span == 1 && query[query_byte_index] < 0x80) ? (u32)query[query_byte_index] : utf8_decode_codepoint(query_view, query_byte_index, query_span);

        if (fold_fuzzy_codepoint_lower(text_codepoint) == fold_fuzzy_codepoint_lower(query_codepoint)) {
            int position_bonus = 0;

            if (text_codepoint_index == 0) {
                position_bonus = 32;
            } else if (previous_codepoint == '/' || previous_codepoint == '\\') {
                position_bonus = 28;
            } else if (is_fuzzy_word_separator_codepoint((u32)previous_codepoint)) {
                position_bonus = 24;
            } else if (is_fuzzy_lowercase_codepoint((u32)previous_codepoint) && is_fuzzy_uppercase_codepoint(text_codepoint)) {
                position_bonus = 20;
            }

            if (start == -1) {
                start             = text_byte_index;
                consecutive_bonus = MAX(position_bonus, 16);
                score            += position_bonus - MIN(text_codepoint_index, 12);
            } else if (text_codepoint_index == previous_match_index + 1) {
                consecutive_bonus = MAX(consecutive_bonus, MAX(position_bonus, 18));
                score            += consecutive_bonus;
            } else {
                int gap           = text_codepoint_index - previous_match_index - 1;
                consecutive_bonus = MAX(position_bonus, 16);
                score            += position_bonus - (3 + gap);
            }

            score += compute_fuzzy_character_case_adjustment(text_codepoint, query_codepoint, smart_case_sensitive);

            if (output_positions != NULL) {
                fuzzy_match_positions_add(&local_positions, text_byte_index);
            }

            previous_match_index = text_codepoint_index;
            end_byte             = text_byte_index + text_span;
            query_byte_index    += query_span;
        }

        previous_codepoint    = (int)text_codepoint;
        text_byte_index      += text_span;
        text_codepoint_index += 1;
    }

    if (query_byte_index >= query_length && start >= 0 && end_byte >= start) {
        int remaining_codepoints = text_codepoint_index;

        if (output_positions != NULL) {
            for (int i = 0; i < local_positions.count; i++) {
                fuzzy_match_positions_add(output_positions, local_positions.byte_offsets[i]);
            }
        }

        result.matched = true;
        result.start   = start;
        result.length  = end_byte - start;
        result.score   = score - (MIN(remaining_codepoints, 64) + MAX(0, remaining_codepoints - 64) / 4);
    }

    return result;
}

Fuzzy_Match_Result fuzzy_match_single_term_bytes(const u8 *text, int text_length, const u8 *query, int query_length, Fuzzy_Match_Positions *output_positions) {
    Fuzzy_Match_Result result = { 0 };

    if (query_length <= 0 || text_length < 1 || !text || !query) {
        return result;
    }

    u32 query_codepoints[FUZZY_MAXIMUM_DYNAMIC_QUERY];
    int query_byte_offsets[FUZZY_MAXIMUM_DYNAMIC_QUERY];
    int query_count = decode_fuzzy_codepoints(query, query_length, query_codepoints, query_byte_offsets, FUZZY_MAXIMUM_DYNAMIC_QUERY);

    if (query_count <= 0) {
        return fuzzy_match_single_term_greedy(text, text_length, query, query_length, output_positions);
    }

    u32 text_codepoints[FUZZY_MAXIMUM_DYNAMIC_TEXT];
    int text_byte_offsets[FUZZY_MAXIMUM_DYNAMIC_TEXT];
    int text_count = decode_fuzzy_codepoints(text, text_length, text_codepoints, text_byte_offsets, FUZZY_MAXIMUM_DYNAMIC_TEXT);

    if (text_count < 0) {
        return fuzzy_match_single_term_greedy(text, text_length, query, query_length, output_positions);
    }

    if (text_count < query_count) {
        return result;
    }

    bool smart_case_sensitive = false;
    u32 query_lower[FUZZY_MAXIMUM_DYNAMIC_QUERY];

    for (int query_index = 0; query_index < query_count; query_index++) {
        if (is_fuzzy_uppercase_codepoint(query_codepoints[query_index])) {
            smart_case_sensitive = true;
        }

        query_lower[query_index] = fold_fuzzy_codepoint_lower(query_codepoints[query_index]);
    }

    u32 text_lower[FUZZY_MAXIMUM_DYNAMIC_TEXT];
    int query_position = 0;

    for (int text_index = 0; text_index < text_count; text_index++) {
        u32 folded             = fold_fuzzy_codepoint_lower(text_codepoints[text_index]);
        text_lower[text_index] = folded;

        if (query_position < query_count && folded == query_lower[query_position]) {
            query_position += 1;
        }
    }

    if (query_position < query_count) {
        return result;
    }

    if (query_count == 1) {
        int best_index = -1;
        int best_score = FUZZY_SCORE_NEGATIVE_INFINITY;

        for (int text_index = 0; text_index < text_count; text_index++) {
            if (text_lower[text_index] != query_lower[0]) continue;

            int score = compute_fuzzy_codepoint_position_bonus(text_codepoints, text_index) +
                        compute_fuzzy_end_boundary_bonus(text_codepoints, text_count, text_index) +
                        compute_fuzzy_character_case_adjustment(text_codepoints[text_index], query_codepoints[0], smart_case_sensitive) -
                        MIN(text_index, 12);

            if (score > best_score) {
                best_score = score;
                best_index = text_index;
            }
        }

        if (best_index >= 0) {
            int start_byte = text_byte_offsets[best_index];
            int end_byte   = (best_index + 1 < text_count) ? text_byte_offsets[best_index + 1] : text_length;

            if (output_positions != NULL) {
                fuzzy_match_positions_add(output_positions, start_byte);
            }

            result.matched = true;
            result.start   = start_byte;
            result.length  = end_byte - start_byte;
            result.score   = best_score - (MIN(text_count, 64) + MAX(0, text_count - 64) / 4);
        }

        return result;
    }

    int score_buffer_a[FUZZY_MAXIMUM_DYNAMIC_TEXT];
    int score_buffer_b[FUZZY_MAXIMUM_DYNAMIC_TEXT];
    int start_buffer_a[FUZZY_MAXIMUM_DYNAMIC_TEXT];
    int start_buffer_b[FUZZY_MAXIMUM_DYNAMIC_TEXT];
    int bonus_buffer_a[FUZZY_MAXIMUM_DYNAMIC_TEXT];
    int bonus_buffer_b[FUZZY_MAXIMUM_DYNAMIC_TEXT];

    int *previous_score = score_buffer_a;
    int *current_score  = score_buffer_b;
    int *previous_start = start_buffer_a;
    int *current_start  = start_buffer_b;
    int *previous_bonus = bonus_buffer_a;
    int *current_bonus  = bonus_buffer_b;

    s16 *choice_table = NULL;

    if (output_positions != NULL) {
        choice_table = memory_allocate_uninitialized(temporary_allocator, (s64)query_count * (s64)text_count * (s64)sizeof(s16));
    }

    for (int text_index = 0; text_index < text_count; text_index++) {
        if (text_lower[text_index] == query_lower[0]) {
            int position_bonus = compute_fuzzy_codepoint_position_bonus(text_codepoints, text_index);
            int score          = position_bonus +
                                 compute_fuzzy_character_case_adjustment(text_codepoints[text_index], query_codepoints[0], smart_case_sensitive) -
                                 MIN(text_index, 12);

            previous_score[text_index] = score;
            previous_start[text_index] = text_index;
            previous_bonus[text_index] = MAX(position_bonus, 16);
        } else {
            previous_score[text_index] = FUZZY_SCORE_NEGATIVE_INFINITY;
            previous_start[text_index] = -1;
            previous_bonus[text_index] = 0;
        }
    }

    for (int query_index = 1; query_index < query_count; query_index++) {
        u32 target_lower      = query_lower[query_index];
        u32 target_codepoint  = query_codepoints[query_index];
        int best_gap_adjusted = FUZZY_SCORE_NEGATIVE_INFINITY;
        int best_gap_start    = -1;
        int best_gap_index    = -1;
        int row_offset        = query_index * text_count;

        for (int text_index = 0; text_index < text_count; text_index++) {
            if (text_index >= 2 && previous_score[text_index - 2] > FUZZY_SCORE_NEGATIVE_INFINITY / 2) {
                int candidate_gap = previous_score[text_index - 2] + (text_index - 2);

                if (candidate_gap > best_gap_adjusted) {
                    best_gap_adjusted = candidate_gap;
                    best_gap_start    = previous_start[text_index - 2];
                    best_gap_index    = text_index - 2;
                }
            }

            if (text_index < query_index || text_lower[text_index] != target_lower) {
                current_score[text_index] = FUZZY_SCORE_NEGATIVE_INFINITY;
                current_start[text_index] = -1;
                current_bonus[text_index] = 0;

                if (choice_table != NULL) {
                    choice_table[row_offset + text_index] = -1;
                }

                continue;
            }

            int position_bonus      = compute_fuzzy_codepoint_position_bonus(text_codepoints, text_index);
            int case_adjustment     = compute_fuzzy_character_case_adjustment(text_codepoints[text_index], target_codepoint, smart_case_sensitive);
            int best_previous_score = FUZZY_SCORE_NEGATIVE_INFINITY;
            int best_previous_start = -1;
            int best_previous_bonus = 0;
            int best_previous_index = -1;

            if (previous_score[text_index - 1] > FUZZY_SCORE_NEGATIVE_INFINITY / 2) {
                int inherited_bonus = MAX(previous_bonus[text_index - 1], MAX(position_bonus, 18));
                best_previous_score = previous_score[text_index - 1] + inherited_bonus + case_adjustment;
                best_previous_start = previous_start[text_index - 1];
                best_previous_bonus = inherited_bonus;
                best_previous_index = text_index - 1;
            }

            if (best_gap_adjusted > FUZZY_SCORE_NEGATIVE_INFINITY / 2) {
                int gapped_score = best_gap_adjusted - text_index - 2 + position_bonus + case_adjustment;

                if (gapped_score > best_previous_score) {
                    best_previous_score = gapped_score;
                    best_previous_start = best_gap_start;
                    best_previous_bonus = MAX(position_bonus, 16);
                    best_previous_index = best_gap_index;
                }
            }

            if (best_previous_score <= FUZZY_SCORE_NEGATIVE_INFINITY / 2) {
                current_score[text_index] = FUZZY_SCORE_NEGATIVE_INFINITY;
                current_start[text_index] = -1;
                current_bonus[text_index] = 0;

                if (choice_table != NULL) {
                    choice_table[row_offset + text_index] = -1;
                }

                continue;
            }

            current_score[text_index] = best_previous_score;
            current_start[text_index] = best_previous_start;
            current_bonus[text_index] = best_previous_bonus;

            if (choice_table != NULL) {
                choice_table[row_offset + text_index] = (s16)best_previous_index;
            }
        }

        int *temporary_score = previous_score;
        previous_score       = current_score;
        current_score        = temporary_score;

        int *temporary_start = previous_start;
        previous_start       = current_start;
        current_start        = temporary_start;

        int *temporary_bonus = previous_bonus;
        previous_bonus       = current_bonus;
        current_bonus        = temporary_bonus;
    }

    int best_score = FUZZY_SCORE_NEGATIVE_INFINITY;
    int best_start = -1;
    int best_end   = -1;

    for (int text_index = query_count - 1; text_index < text_count; text_index++) {
        if (previous_score[text_index] <= FUZZY_SCORE_NEGATIVE_INFINITY / 2) continue;

        int candidate_score = previous_score[text_index] + compute_fuzzy_end_boundary_bonus(text_codepoints, text_count, text_index);

        if (candidate_score > best_score) {
            best_score = candidate_score;
            best_start = previous_start[text_index];
            best_end   = text_index;
        }
    }

    if (best_start >= 0 && best_end >= best_start) {
        if (output_positions != NULL && choice_table != NULL) {
            int trace_index = best_end;

            for (int query_index = query_count - 1; query_index >= 0 && trace_index >= 0; query_index--) {
                fuzzy_match_positions_add(output_positions, text_byte_offsets[trace_index]);

                if (query_index > 0) {
                    trace_index = (int)choice_table[query_index * text_count + trace_index];
                }
            }
        }

        int start_byte = text_byte_offsets[best_start];
        int end_byte   = (best_end + 1 < text_count) ? text_byte_offsets[best_end + 1] : text_length;

        result.matched = true;
        result.start   = start_byte;
        result.length  = end_byte - start_byte;
        result.score   = best_score - (MIN(text_count, 64) + MAX(0, text_count - 64) / 4);
    }

    return result;
}

Fuzzy_Match_Result fuzzy_match_bytes_with_positions(const u8 *text, int text_length, const u8 *query, int query_length, Fuzzy_Match_Positions *output_positions) {
    Fuzzy_Match_Result result = { 0 };

    if (query_length <= 0 || text_length <= 0 || !text || !query) {
        return result;
    }

    int index               = 0;
    int term_count          = 0;
    int total_score         = 0;
    int minimum_start       = text_length;
    int maximum_end         = 0;
    int previous_term_start = -1;

    Fuzzy_Match_Positions collected_positions = { 0 };

    while (index < query_length) {
        while (index < query_length && (query[index] == ' ' || query[index] == '\t')) {
            index += 1;
        }

        if (index >= query_length) break;

        int term_start = index;

        while (index < query_length && query[index] != ' ' && query[index] != '\t') {
            index += 1;
        }

        int term_length = index - term_start;

        Fuzzy_Match_Result term_result = fuzzy_match_single_term_bytes(text, text_length, query + term_start, term_length, output_positions ? &collected_positions : NULL);

        if (!term_result.matched) {
            return (Fuzzy_Match_Result) { 0 };
        }

        total_score += term_result.score;

        if (term_count > 0 && term_result.start >= previous_term_start) {
            total_score += 8;
        }

        if (term_result.start < minimum_start) {
            minimum_start = term_result.start;
        }

        if (term_result.start + term_result.length > maximum_end) {
            maximum_end = term_result.start + term_result.length;
        }

        previous_term_start = term_result.start;
        term_count         += 1;
    }

    if (term_count == 0) {
        return result;
    }

    if (output_positions != NULL) {
        for (int i = 0; i < collected_positions.count; i++) {
            fuzzy_match_positions_add(output_positions, collected_positions.byte_offsets[i]);
        }
    }

    result.matched = true;
    result.start   = minimum_start;
    result.length  = MAX(0, maximum_end - minimum_start);
    result.score   = total_score;

    return result;
}

Fuzzy_Match_Result fuzzy_match_bytes(const u8 *text, int text_length, const u8 *query, int query_length) {
    return fuzzy_match_bytes_with_positions(text, text_length, query, query_length, NULL);
}

Fuzzy_Match_Result fuzzy_match_string(String text, String query) {
    return fuzzy_match_bytes_with_positions(text.data, text.count, query.data, query.count, NULL);
}

Fuzzy_Match_Result fuzzy_match_cstring(const char *text, String query) {
    if (!text) return (Fuzzy_Match_Result) { 0 };
    return fuzzy_match_bytes_with_positions((const u8 *)text, (int)strlen(text), query.data, query.count, NULL);
}

Fuzzy_Match_Result fuzzy_match_cstring_with_positions(const char *text, String query, Fuzzy_Match_Positions *output_positions) {
    if (!text) return (Fuzzy_Match_Result) { 0 };
    return fuzzy_match_bytes_with_positions((const u8 *)text, (int)strlen(text), query.data, query.count, output_positions);
}

String get_fuzzy_path_basename(String path) {
    int effective_length = path.count;

    while (effective_length > 0 && (path.data[effective_length - 1] == '/' || path.data[effective_length - 1] == '\\')) {
        effective_length -= 1;
    }

    if (effective_length == 0) return path;
    if (effective_length == 1 && path.data[0] == '.') return path;

    for (int i = effective_length - 1; i >= 0; i--) {
        if (path.data[i] == '/' || path.data[i] == '\\') {
            return slice(path, i + 1, effective_length - i - 1);
        }
    }

    return slice(path, 0, effective_length);
}

int count_path_directory_depth(String path) {
    int effective_length = path.count;

    while (effective_length > 0 && (path.data[effective_length - 1] == '/' || path.data[effective_length - 1] == '\\')) {
        effective_length -= 1;
    }

    int start = 0;

    if (effective_length >= 2 && path.data[0] == '.' && (path.data[1] == '/' || path.data[1] == '\\')) {
        start = 2;
    }

    int depth = 0;

    for (int i = start; i < effective_length; i++) {
        if (path.data[i] == '/' || path.data[i] == '\\') {
            depth += 1;
        }
    }

    return depth;
}

bool fuzzy_match_file_path_with_positions(String path, String basename, String query, int *output_score, Fuzzy_Match_Positions *output_positions) {
    if (path.count <= 0 || query.count <= 0 || !path.data || !query.data) return false;

    int directory_depth       = count_path_directory_depth(path);
    int effective_path_length = path.count;

    while (effective_path_length > 0 && (path.data[effective_path_length - 1] == '/' || path.data[effective_path_length - 1] == '\\')) {
        effective_path_length -= 1;
    }

    int directory_prefix_length = MAX(0, effective_path_length - basename.count);
    int basename_offset         = (basename.data >= path.data && basename.data <= path.data + path.count) ? (int)(basename.data - path.data) : 0;

    int index               = 0;
    int term_count          = 0;
    int total_score         = 0;
    int previous_term_start = -1;
    bool any_basename_match = false;

    Fuzzy_Match_Positions collected_positions = { 0 };

    while (index < query.count) {
        while (index < query.count && (query.data[index] == ' ' || query.data[index] == '\t')) {
            index += 1;
        }

        if (index >= query.count) break;

        int term_start = index;

        while (index < query.count && query.data[index] != ' ' && query.data[index] != '\t') {
            index += 1;
        }

        int term_length = index - term_start;

        Fuzzy_Match_Positions term_path_positions     = { 0 };
        Fuzzy_Match_Positions term_basename_positions = { 0 };

        Fuzzy_Match_Result path_match = fuzzy_match_single_term_bytes(path.data, path.count, query.data + term_start, term_length, output_positions ? &term_path_positions : NULL);

        if (!path_match.matched) return false;

        int term_score         = path_match.score;
        int term_start_in_path = path_match.start;
        bool use_basename      = false;

        Fuzzy_Match_Result basename_match = fuzzy_match_single_term_bytes(basename.data, basename.count, query.data + term_start, term_length, output_positions ? &term_basename_positions : NULL);

        if (basename_match.matched) {
            int basename_score = basename_match.score + 36;

            if (basename_match.start == 0 && basename_match.length == term_length) {
                if (basename.count == term_length) {
                    basename_score += 32;
                } else if (basename.data[term_length] == '.') {
                    basename_score += 16;
                } else if (is_fuzzy_word_separator(basename.data[term_length])) {
                    basename_score += 8;
                }
            }

            if (basename_score >= term_score) {
                term_score         = basename_score;
                term_start_in_path = basename_offset + basename_match.start;
                use_basename       = true;
                any_basename_match = true;
            }
        }

        if (output_positions != NULL) {
            if (use_basename) {
                for (int i = 0; i < term_basename_positions.count; i++) {
                    fuzzy_match_positions_add(&collected_positions, basename_offset + term_basename_positions.byte_offsets[i]);
                }
            } else {
                for (int i = 0; i < term_path_positions.count; i++) {
                    fuzzy_match_positions_add(&collected_positions, term_path_positions.byte_offsets[i]);
                }
            }
        }

        if (term_count > 0 && term_start_in_path >= previous_term_start) {
            total_score += 8;
        }

        total_score        += term_score;
        previous_term_start = term_start_in_path;
        term_count         += 1;
    }

    if (term_count == 0) return false;

    total_score -= MIN(directory_depth, 8) * 3;

    if (any_basename_match) {
        total_score -= MIN(directory_prefix_length, 40) / 5;
    }

    if (output_positions != NULL) {
        for (int i = 0; i < collected_positions.count; i++) {
            fuzzy_match_positions_add(output_positions, collected_positions.byte_offsets[i]);
        }
    }

    if (output_score != NULL) {
        *output_score = total_score;
    }

    return true;
}

bool fuzzy_match_file_path(String path, String basename, String query, int *output_score) {
    return fuzzy_match_file_path_with_positions(path, basename, query, output_score, NULL);
}

bool parse_fuzzy_positive_integer(const u8 *bytes, int start, int end, int *output_value) {
    if (start >= end) return false;

    int value = 0;

    for (int i = start; i < end; i++) {
        u8 byte = bytes[i];

        if (byte < '0' || byte > '9') return false;

        int digit = byte - '0';

        if (value <= (INT_MAX - digit) / 10) {
            value = value * 10 + digit;
        } else {
            value = INT_MAX;
        }
    }

    *output_value = MAX(1, value);

    return true;
}

void parse_file_explorer_query(String raw_query, String *output_path_query, bool *output_has_location, int *output_line_number, int *output_column_number) {
    int end = raw_query.count;

    while (end > 0 && (raw_query.data[end - 1] == ' ' || raw_query.data[end - 1] == '\t')) {
        end -= 1;
    }

    String trimmed_query = slice(raw_query, 0, end);

    String path_query = trimmed_query;
    bool has_location = false;
    int line_number   = 1;
    int column_number = 1;

    int last_colon = -1;

    for (int i = trimmed_query.count - 1; i >= 0; i--) {
        u8 byte = trimmed_query.data[i];

        if (byte == ':') {
            last_colon = i;
            break;
        }

        if (byte < '0' || byte > '9') {
            break;
        }
    }

    if (last_colon > 0) {
        int previous_colon = -1;

        for (int i = last_colon - 1; i >= 0; i--) {
            u8 byte = trimmed_query.data[i];

            if (byte == ':') {
                previous_colon = i;
                break;
            }

            if (byte < '0' || byte > '9') {
                break;
            }
        }

        int location_colon = last_colon;
        bool two_part      = false;

        if (previous_colon > 0 && previous_colon + 1 < last_colon) {
            location_colon = previous_colon;
            two_part       = true;
        }

        bool prefix_has_content = false;

        for (int i = 0; i < location_colon; i++) {
            if (trimmed_query.data[i] != ' ' && trimmed_query.data[i] != '\t') {
                prefix_has_content = true;
                break;
            }
        }

        if (prefix_has_content) {
            if (two_part) {
                int parsed_line   = 1;
                int parsed_column = 1;

                if (parse_fuzzy_positive_integer(trimmed_query.data, location_colon + 1, last_colon, &parsed_line)) {
                    path_query   = slice(trimmed_query, 0, location_colon);
                    line_number  = parsed_line;
                    has_location = true;

                    if (last_colon + 1 < trimmed_query.count && parse_fuzzy_positive_integer(trimmed_query.data, last_colon + 1, trimmed_query.count, &parsed_column)) {
                        column_number = parsed_column;
                    }
                }
            } else if (last_colon + 1 == trimmed_query.count) {
                path_query = slice(trimmed_query, 0, last_colon);
            } else {
                int parsed_line = 1;

                if (parse_fuzzy_positive_integer(trimmed_query.data, last_colon + 1, trimmed_query.count, &parsed_line)) {
                    path_query   = slice(trimmed_query, 0, last_colon);
                    line_number  = parsed_line;
                    has_location = true;
                }
            }
        }
    }

    if (output_path_query != NULL)    *output_path_query    = path_query;
    if (output_has_location != NULL)  *output_has_location  = has_location;
    if (output_line_number != NULL)   *output_line_number   = line_number;
    if (output_column_number != NULL) *output_column_number = column_number;
}

typedef struct buffer_match_candidate {
    int buffer_index;
    int score;
    int order;
} Buffer_Match_Candidate;

int compare_buffer_match_candidates(const void *left_pointer, const void *right_pointer) {
    const Buffer_Match_Candidate *left  = (const Buffer_Match_Candidate *)left_pointer;
    const Buffer_Match_Candidate *right = (const Buffer_Match_Candidate *)right_pointer;

    if (left->score != right->score) {
        return (left->score > right->score) ? -1 : 1;
    }

    if (left->order != right->order) {
        return (left->order < right->order) ? -1 : 1;
    }

    return 0;
}

void rebuild_buffer_dialog_entries(void) {
    buffer_dialog_entries.count = 0;

    View *view = ensure_current_view();

    if (view->buffer_stack.count == 0 && buffers.count > 0) {
        push_buffer_to_current_view(current_buffer);
    }

    Array_Int ordered_buffers = array_int_new_with_allocator(temporary_allocator);

    for (int i = view->buffer_stack.count - 1; i >= 0; i--) {
        array_int_add(&ordered_buffers, view->buffer_stack.data[i].buffer_index);
    }

    for (int i = 0; i < buffers.count; i++) {
        bool already_listed = false;

        for (int entry_index = 0; entry_index < ordered_buffers.count; entry_index++) {
            if (ordered_buffers.data[entry_index] == i) {
                already_listed = true;
                break;
            }
        }

        if (!already_listed) {
            array_int_add(&ordered_buffers, i);
        }
    }

    if (buffer_dialog_query.count == 0) {
        for (int i = 0; i < ordered_buffers.count; i++) {
            array_int_add(&buffer_dialog_entries, ordered_buffers.data[i]);
        }
    } else if (ordered_buffers.count > 0) {
        Buffer_Match_Candidate *candidates = memory_allocate_uninitialized(temporary_allocator, sizeof(Buffer_Match_Candidate) * (s64)ordered_buffers.count);
        int candidate_count                = 0;

        for (int i = 0; i < ordered_buffers.count; i++) {
            int buffer_index = ordered_buffers.data[i];

            String display_name = string_new_with_capacity_and_allocator(buffers.data[buffer_index].filename.count + 32, temporary_allocator);

            if (buffers.data[buffer_index].filename.count > 0) {
                string_append(&display_name, buffers.data[buffer_index].filename);
            } else if (buffers.data[buffer_index].untitled_number > 0) {
                char untitled_buffer[64];
                int untitled_length = snprintf(untitled_buffer, sizeof(untitled_buffer), "Untitled %d", buffers.data[buffer_index].untitled_number);

                if (untitled_length > 0) {
                    string_append_bytes(&display_name, untitled_buffer, MIN(untitled_length, (int)sizeof(untitled_buffer) - 1));
                }
            } else {
                string_append_cstring(&display_name, "Untitled");
            }

            String basename = get_fuzzy_path_basename(display_name);
            int score       = 0;

            if (!fuzzy_match_file_path(display_name, basename, buffer_dialog_query, &score)) continue;

            candidates[candidate_count++] = (Buffer_Match_Candidate) {
                .buffer_index = buffer_index,
                .score        = score,
                .order        = i,
            };
        }

        if (candidate_count > 1) {
            qsort(candidates, (size_t)candidate_count, sizeof(Buffer_Match_Candidate), compare_buffer_match_candidates);
        }

        for (int i = 0; i < candidate_count; i++) {
            array_int_add(&buffer_dialog_entries, candidates[i].buffer_index);
        }
    }

    buffer_dialog_index = 0;

    dialog_scroll_reset(&buffer_dialog_scroll);
}

void text_input_reset_keeping_text(Text_Input *input);

void open_buffer_list(void) {
    buffer_dialog_query.count = 0;

    text_input_reset_keeping_text(&buffer_dialog_text_input);
    rebuild_buffer_dialog_entries();

    editor_mode         = MODE_BUFFER_LIST;
    buffer_dialog_index = (buffer_dialog_entries.count > 1) ? 1 : 0;

    dialog_scroll_reset(&buffer_dialog_scroll);
}

void wrap_list_selection_index(int *selected_index, int item_count, int delta) {
    if (item_count <= 0) return;

    int next_index = (*selected_index + delta) % item_count;

    if (next_index < 0) next_index += item_count;

    *selected_index = next_index;
}

void move_buffer_dialog_selection(int delta) {
    wrap_list_selection_index(&buffer_dialog_index, buffer_dialog_entries.count, delta);
    dialog_scroll_follow_selection(&buffer_dialog_scroll);
}

void switch_to_buffer_dialog_selection(void) {
    editor_mode = MODE_NORMAL;

    if (buffer_dialog_entries.count == 0) return;

    buffer_dialog_index = MIN(MAX(0, buffer_dialog_index), buffer_dialog_entries.count - 1);

    push_buffer_to_current_view(buffer_dialog_entries.data[buffer_dialog_index]);
}

bool get_word_range_at(const Buffer *buffer, int byte_x, int line_y, int *output_start_x, int *output_end_x) {
    assert(buffer->lines.count > 0);

    int clamped_y = MIN(MAX(0, line_y), buffer->lines.count - 1);
    String line   = buffer->lines.data[clamped_y];

    if (line.count == 0) {
        if (output_start_x) *output_start_x = 0;
        if (output_end_x)   *output_end_x   = 0;

        return false;
    }

    int cursor_x = MIN(MAX(0, byte_x), line.count);
    int anchor   = -1;

    if (cursor_x < line.count && is_word_character(line.data[cursor_x])) {
        anchor = cursor_x;
    } else if (cursor_x > 0 && is_word_character(line.data[cursor_x - 1])) {
        anchor = cursor_x - 1;
    } else if (cursor_x < line.count) {
        anchor = cursor_x;
    } else {
        anchor = line.count - 1;
    }

    int start = anchor;
    int end   = anchor + 1;

    if (is_word_character(line.data[anchor])) {
        while (start > 0 && is_word_character(line.data[start - 1])) start -= 1;
        while (end < line.count && is_word_character(line.data[end])) end += 1;
    } else if (is_ascii_space((char)line.data[anchor])) {
        while (start > 0 && is_ascii_space((char)line.data[start - 1])) start -= 1;
        while (end < line.count && is_ascii_space((char)line.data[end])) end += 1;
    } else {
        while (start > 0 && !is_word_character(line.data[start - 1]) && !is_ascii_space((char)line.data[start - 1])) start -= 1;
        while (end < line.count && !is_word_character(line.data[end]) && !is_ascii_space((char)line.data[end])) end += 1;
    }

    if (output_start_x) *output_start_x = start;
    if (output_end_x)   *output_end_x   = end;

    return true;
}

void select_word_for_cursor(Buffer *buffer, Cursor_State *cursor) {
    assert(cursor->y >= 0 && cursor->y < buffer->lines.count);

    int start = 0;
    int end   = 0;

    if (!get_word_range_at(buffer, cursor->x, cursor->y, &start, &end)) {
        cursor->has_selection = false;
        return;
    }

    cursor->has_selection        = true;
    cursor->selection_anchor_y   = cursor->y;
    cursor->selection_anchor_x   = start;
    cursor->x                    = end;
    cursor->has_preferred_column = false;
}

bool cursor_has_non_empty_selection(Cursor_State cursor) {
    return cursor.has_selection && (cursor.x != cursor.selection_anchor_x || cursor.y != cursor.selection_anchor_y);
}

void cursor_get_ordered_selection(Cursor_State cursor, int *output_start_x, int *output_start_y, int *output_end_x, int *output_end_y) {
    if (compare_buffer_positions(cursor.selection_anchor_x, cursor.selection_anchor_y, cursor.x, cursor.y) <= 0) {
        *output_start_x = cursor.selection_anchor_x;
        *output_start_y = cursor.selection_anchor_y;
        *output_end_x   = cursor.x;
        *output_end_y   = cursor.y;
    } else {
        *output_start_x = cursor.x;
        *output_start_y = cursor.y;
        *output_end_x   = cursor.selection_anchor_x;
        *output_end_y   = cursor.selection_anchor_y;
    }
}

bool position_ranges_overlap(int first_start_x, int first_start_y, int first_end_x, int first_end_y, int second_start_x, int second_start_y, int second_end_x, int second_end_y) {
    if (compare_buffer_positions(first_end_x, first_end_y, second_start_x, second_start_y) <= 0) return false;
    if (compare_buffer_positions(second_end_x, second_end_y, first_start_x, first_start_y) <= 0) return false;

    return true;
}

bool selection_overlaps_any_cursor(const View_Buffer_State *view_state, int start_x, int start_y, int end_x, int end_y) {
    Cursor_State primary = get_primary_cursor_state(view_state);

    if (cursor_has_non_empty_selection(primary)) {
        int candidate_start_x = 0;
        int candidate_start_y = 0;
        int candidate_end_x   = 0;
        int candidate_end_y   = 0;

        cursor_get_ordered_selection(primary, &candidate_start_x, &candidate_start_y, &candidate_end_x, &candidate_end_y);

        if (position_ranges_overlap(start_x, start_y, end_x, end_y, candidate_start_x, candidate_start_y, candidate_end_x, candidate_end_y)) {
            return true;
        }
    }

    for (int i = 0; i < view_state->extra_cursors.count; i++) {
        Cursor_State extra = view_state->extra_cursors.data[i];

        if (cursor_has_non_empty_selection(extra)) {
            int candidate_start_x = 0;
            int candidate_start_y = 0;
            int candidate_end_x   = 0;
            int candidate_end_y   = 0;

            cursor_get_ordered_selection(extra, &candidate_start_x, &candidate_start_y, &candidate_end_x, &candidate_end_y);

            if (position_ranges_overlap(start_x, start_y, end_x, end_y, candidate_start_x, candidate_start_y, candidate_end_x, candidate_end_y)) {
                return true;
            }
        } else if (compare_buffer_positions(extra.x, extra.y, start_x, start_y) >= 0 && compare_buffer_positions(extra.x, extra.y, end_x, end_y) <= 0) {
            return true;
        }
    }

    return false;
}

bool text_is_word_only(String text) {
    if (text.count <= 0) return false;

    int index = 0;

    while (index < text.count) {
        if (!is_word_character_at(text, index)) return false;

        int span = utf8_character_byte_count(text, index);
        index   += MAX(1, span);
    }

    return true;
}

bool range_has_word_boundaries(const Buffer *buffer, int start_x, int start_y, int end_x, int end_y) {
    if (start_y < 0 || start_y >= buffer->lines.count || end_y < 0 || end_y >= buffer->lines.count) return false;

    String start_line = buffer->lines.data[start_y];
    String end_line   = buffer->lines.data[end_y];

    if (start_x > 0 && start_x <= start_line.count) {
        int previous_start = utf8_step_codepoint_backward(start_line, start_x);

        if (is_word_character_at(start_line, previous_start)) {
            return false;
        }
    }

    if (end_x >= 0 && end_x < end_line.count && is_word_character_at(end_line, end_x)) {
        return false;
    }

    return true;
}

bool buffer_matches_needle_at(const Buffer *buffer, int start_x, int start_y, String needle, int *output_end_x, int *output_end_y) {
    if (needle.count <= 0 || start_y < 0 || start_y >= buffer->lines.count) return false;

    int row           = start_y;
    int column        = start_x;
    int needle_offset = 0;

    while (needle_offset < needle.count) {
        if (row >= buffer->lines.count) return false;

        String line            = buffer->lines.data[row];
        u8 *newline_position   = memchr(needle.data + needle_offset, '\n', (size_t)(needle.count - needle_offset));
        int segment_length     = newline_position ? (int)(newline_position - (needle.data + needle_offset)) : (needle.count - needle_offset);

        if (column + segment_length > line.count) return false;

        if (segment_length > 0 && memcmp(line.data + column, needle.data + needle_offset, (size_t)segment_length) != 0) {
            return false;
        }

        needle_offset += segment_length;

        if (newline_position != NULL) {
            if (column + segment_length != line.count) return false;

            needle_offset += 1;
            row           += 1;
            column         = 0;

            if (needle_offset == needle.count) {
                if (row >= buffer->lines.count) return false;

                *output_end_x = 0;
                *output_end_y = row;

                return true;
            }
        } else {
            *output_end_x = column + segment_length;
            *output_end_y = row;

            return true;
        }
    }

    return false;
}

bool find_next_unselected_occurrence(const Buffer *buffer, const View_Buffer_State *view_state, String needle, bool whole_word_only, int search_start_x, int search_start_y, int *output_start_x, int *output_start_y, int *output_end_x, int *output_end_y) {
    if (!buffer || !view_state || needle.count <= 0 || buffer->lines.count <= 0) return false;

    int clamped_start_y = MIN(MAX(0, search_start_y), buffer->lines.count - 1);
    int clamped_start_x = MIN(MAX(0, search_start_x), buffer->lines.data[clamped_start_y].count);
    u8 first_byte       = needle.data[0];

    for (int pass_index = 0; pass_index < 2; pass_index++) {
        int row_start = (pass_index == 0) ? clamped_start_y : 0;
        int row_end   = (pass_index == 0) ? (buffer->lines.count - 1) : clamped_start_y;

        for (int row = row_start; row <= row_end; row++) {
            String line        = buffer->lines.data[row];
            int minimum_column = (pass_index == 0 && row == clamped_start_y) ? clamped_start_x : 0;
            int maximum_column = (pass_index == 1 && row == clamped_start_y) ? clamped_start_x : line.count;

            if (minimum_column > maximum_column) continue;

            if (first_byte == '\n') {
                if (line.count >= minimum_column && line.count <= maximum_column) {
                    int end_x = 0;
                    int end_y = 0;

                    if (buffer_matches_needle_at(buffer, line.count, row, needle, &end_x, &end_y) &&
                        (!whole_word_only || range_has_word_boundaries(buffer, line.count, row, end_x, end_y)) &&
                        !selection_overlaps_any_cursor(view_state, line.count, row, end_x, end_y)) {
                        *output_start_x = line.count;
                        *output_start_y = row;
                        *output_end_x   = end_x;
                        *output_end_y   = end_y;

                        return true;
                    }
                }

                continue;
            }

            int column = minimum_column;

            while (column < maximum_column) {
                u8 *match_pointer = memchr(line.data + column, first_byte, (size_t)(maximum_column - column));

                if (!match_pointer) break;

                int match_column = (int)(match_pointer - line.data);
                int end_x        = 0;
                int end_y        = 0;

                if (buffer_matches_needle_at(buffer, match_column, row, needle, &end_x, &end_y) &&
                    (!whole_word_only || range_has_word_boundaries(buffer, match_column, row, end_x, end_y)) &&
                    !selection_overlaps_any_cursor(view_state, match_column, row, end_x, end_y)) {
                    *output_start_x = match_column;
                    *output_start_y = row;
                    *output_end_x   = end_x;
                    *output_end_y   = end_y;

                    return true;
                }

                column = match_column + 1;
            }
        }
    }

    return false;
}

void select_word(void) {
    Buffer *buffer                = get_current_buffer();
    View_Buffer_State *view_state = get_current_view_state();
    buffer->batch_kind            = BATCH_NONE;

    if (!view_state_has_multiple_cursors(view_state)) {
        Cursor_State primary = get_primary_cursor_state(view_state);

        if (!cursor_has_non_empty_selection(primary)) {
            select_word_for_cursor(buffer, &primary);
            set_primary_cursor_state(view_state, primary);

            view_state->manual_scroll = false;

            if (cursor_has_non_empty_selection(primary)) {
                int start_x = 0;
                int start_y = 0;
                int end_x   = 0;
                int end_y   = 0;

                cursor_get_ordered_selection(primary, &start_x, &start_y, &end_x, &end_y);

                String selected = get_range_text(buffer, start_x, start_y, end_x, end_y);
                view_state->occurrence_match_whole_word = text_is_word_only(selected);
                string_free(&selected);
            } else {
                view_state->occurrence_match_whole_word = false;
            }

            return;
        }
    } else {
        bool any_unselected = !cursor_has_non_empty_selection(get_primary_cursor_state(view_state));

        for (int i = 0; i < view_state->extra_cursors.count && !any_unselected; i++) {
            if (!cursor_has_non_empty_selection(view_state->extra_cursors.data[i])) {
                any_unselected = true;
            }
        }

        if (any_unselected) {
            int cursor_count        = 1 + view_state->extra_cursors.count;
            Indexed_Cursor *cursors = memory_allocate_uninitialized(temporary_allocator, sizeof(Indexed_Cursor) * (s64)cursor_count);
            int merged_count        = collect_buffer_cursors_sorted(buffer, view_state, cursors);

            for (int i = 0; i < merged_count; i++) {
                if (!cursor_has_non_empty_selection(cursors[i].cursor)) {
                    select_word_for_cursor(buffer, &cursors[i].cursor);
                }
            }

            write_back_sorted_merged_cursors(buffer, view_state, cursors, merged_count);
            view_state->manual_scroll = false;

            return;
        }
    }

    Cursor_State primary = get_primary_cursor_state(view_state);

    if (!cursor_has_non_empty_selection(primary)) return;

    int primary_start_x = 0;
    int primary_start_y = 0;
    int primary_end_x   = 0;
    int primary_end_y   = 0;

    cursor_get_ordered_selection(primary, &primary_start_x, &primary_start_y, &primary_end_x, &primary_end_y);

    String needle = get_range_text(buffer, primary_start_x, primary_start_y, primary_end_x, primary_end_y);

    if (needle.count <= 0) {
        string_free(&needle);
        return;
    }

    bool whole_word_only = view_state->occurrence_match_whole_word && text_is_word_only(needle) && range_has_word_boundaries(buffer, primary_start_x, primary_start_y, primary_end_x, primary_end_y);
    int match_start_x    = 0;
    int match_start_y    = 0;
    int match_end_x      = 0;
    int match_end_y      = 0;
    bool found           = find_next_unselected_occurrence(buffer, view_state, needle, whole_word_only, primary_end_x, primary_end_y, &match_start_x, &match_start_y, &match_end_x, &match_end_y);

    string_free(&needle);

    if (!found) return;

    int before_x                    = view_state->cursor_x;
    int before_y                    = view_state->cursor_y;
    Array_Cursor_State extra_before = clone_cursor_state_array(&view_state->extra_cursors);
    int vertical_direction_before   = view_state->vertical_cursor_direction;
    int vertical_steps_before       = view_state->vertical_cursor_steps;

    array_cursor_state_add(&view_state->extra_cursors, primary);

    set_primary_cursor_state(view_state, (Cursor_State) {
        .x                    = match_end_x,
        .y                    = match_end_y,
        .selection_anchor_x   = match_start_x,
        .selection_anchor_y   = match_start_y,
        .has_selection        = true,
        .has_preferred_column = false,
    });

    view_state->manual_scroll = false;

    reset_vertical_cursor_tracking(view_state);
    normalize_and_merge_cursors(buffer, view_state);
    record_cursor_state_operation(buffer, view_state, before_x, before_y, extra_before, vertical_direction_before, vertical_steps_before);
}

void select_all(void) {
    Buffer *buffer                = get_current_buffer();
    View_Buffer_State *view_state = get_current_view_state();
    buffer->batch_kind            = BATCH_NONE;
    assert(buffer->lines.count > 0);

    bool had_extra_cursors          = (view_state->extra_cursors.count > 0);
    int before_x                    = view_state->cursor_x;
    int before_y                    = view_state->cursor_y;
    Array_Cursor_State extra_before = had_extra_cursors ? clone_cursor_state_array(&view_state->extra_cursors) : (Array_Cursor_State) { 0 };
    int vertical_direction_before   = view_state->vertical_cursor_direction;
    int vertical_steps_before       = view_state->vertical_cursor_steps;

    clear_extra_cursors(view_state);
    reset_cursor_preferred_columns(view_state);

    int last_y = buffer->lines.count - 1;
    int last_x = buffer->lines.data[last_y].count;

    if (last_y == 0 && last_x == 0) {
        view_state->cursor_x      = 0;
        view_state->cursor_y      = 0;
        view_state->has_selection = false;
    } else {
        view_state->has_selection      = true;
        view_state->selection_anchor_x = 0;
        view_state->selection_anchor_y = 0;
        view_state->cursor_x           = last_x;
        view_state->cursor_y           = last_y;
    }

    if (had_extra_cursors) {
        record_cursor_state_operation(buffer, view_state, before_x, before_y, extra_before, vertical_direction_before, vertical_steps_before);
    }
}

void select_line_at(const Buffer *buffer, View_Buffer_State *view_state, int line_y) {
    assert(buffer->lines.count > 0);

    int clamped_y   = MIN(MAX(0, line_y), buffer->lines.count - 1);
    int line_length = buffer->lines.data[clamped_y].count;

    reset_cursor_preferred_columns(view_state);

    view_state->has_selection      = (line_length > 0);
    view_state->selection_anchor_x = 0;
    view_state->selection_anchor_y = clamped_y;
    view_state->cursor_x           = line_length;
    view_state->cursor_y           = clamped_y;
}

int find_subbytes_forward(const u8 *haystack, int haystack_length, const u8 *needle, int needle_length, int start_at) {
    if (needle_length <= 0 || start_at < 0 || start_at + needle_length > haystack_length) return -1;

    int limit    = haystack_length - needle_length;
    int position = start_at;

    while (position <= limit) {
        const u8 *hit = memchr(haystack + position, needle[0], (size_t)(limit - position + 1));

        if (!hit) return -1;

        int index = (int)(hit - haystack);

        if (needle_length == 1 || memcmp(hit + 1, needle + 1, (size_t)(needle_length - 1)) == 0) {
            return index;
        }

        position = index + 1;
    }

    return -1;
}

#define MAXIMUM_FILE_SEARCH_MATCHES 20000

bool line_match_satisfies_whole_word(String line, int match_x, int match_length) {
    if (match_x > 0 && match_x <= line.count) {
        int previous_start = utf8_step_codepoint_backward(line, match_x);

        if (is_word_character_at(line, previous_start)) {
            return false;
        }
    }

    int end_x = match_x + match_length;

    if (end_x >= 0 && end_x < line.count && is_word_character_at(line, end_x)) {
        return false;
    }

    return true;
}

int find_subbytes_forward_with_options(const u8 *haystack, int haystack_length, const u8 *needle, int needle_length, int start_at, bool case_sensitive, bool whole_word) {
    int position = start_at;
    String line  = { .data = (u8 *)(uintptr_t)haystack, .count = haystack_length, .flags = STRING_BORROWED };

    while (position <= haystack_length - needle_length) {
        int hit = case_sensitive
            ? find_subbytes_forward(haystack, haystack_length, needle, needle_length, position)
            : find_subbytes_forward_case_insensitive(haystack, haystack_length, needle, needle_length, position);

        if (hit == -1) return -1;

        if (!whole_word || line_match_satisfies_whole_word(line, hit, needle_length)) {
            return hit;
        }

        position = hit + 1;
    }

    return -1;
}

void apply_search_match_range(const Buffer *buffer, View_Buffer_State *view_state, int match_x, int match_y, int match_length) {
    assert(buffer->lines.count > 0);

    int clamped_y      = MIN(MAX(0, match_y), buffer->lines.count - 1);
    String line        = buffer->lines.data[clamped_y];
    int clamped_x      = clamp_utf8_byte_index(line, match_x);
    int clamped_end_x  = clamp_utf8_byte_index(line, clamped_x + MAX(0, match_length));

    search_has_match = true;

    clear_extra_cursors(view_state);
    reset_cursor_preferred_columns(view_state);

    view_state->has_selection      = (clamped_end_x != clamped_x);
    view_state->selection_anchor_y = clamped_y;
    view_state->selection_anchor_x = clamped_x;
    view_state->cursor_y           = clamped_y;
    view_state->cursor_x           = clamped_end_x;
}

void apply_search_match_at(const Buffer *buffer, View_Buffer_State *view_state, int match_x, int match_y) {
    apply_search_match_range(buffer, view_state, match_x, match_y, search_query.count);
}

void update_search_counts(Buffer *buffer, int active_x, int active_y) {
    search_match_count = 0;
    search_match_index = 0;

    if (search_query.count == 0) return;

    for (int y = 0; y < buffer->lines.count; y++) {
        String line  = buffer->lines.data[y];
        int position = 0;

        while (position <= line.count - search_query.count) {
            int hit = find_subbytes_forward_with_options(line.data, line.count, search_query.data, search_query.count, position, search_case_sensitive, search_whole_word);

            if (hit == -1) break;

            search_match_count += 1;

            if (y == active_y && hit == active_x) {
                search_match_index = search_match_count;
            }

            position = hit + 1;
        }
    }
}

void center_cursor_in_viewport(Buffer *buffer, View_Buffer_State *view_state);

bool find_match_from(int from_x, int from_y) {
    Buffer *buffer                = get_current_buffer();
    View_Buffer_State *view_state = get_current_view_state();
    assert(buffer->lines.count > 0);

    if (search_query.count == 0) {
        search_has_match          = false;
        search_match_count        = 0;
        search_match_index        = 0;
        view_state->has_selection = false;

        reset_cursor_preferred_columns(view_state);

        int clamped_origin_y = MIN(MAX(0, search_origin_y), buffer->lines.count - 1);
        view_state->cursor_y = clamped_origin_y;
        view_state->cursor_x = clamp_utf8_byte_index(buffer->lines.data[clamped_origin_y], search_origin_x);

        return false;
    }

    int start_y = MIN(MAX(0, from_y), buffer->lines.count - 1);
    int start_x = clamp_utf8_byte_index(buffer->lines.data[start_y], from_x);

    for (int offset = 0; offset <= buffer->lines.count; offset++) {
        int y       = (start_y + offset) % buffer->lines.count;
        String line = buffer->lines.data[y];

        int line_start = 0;
        int line_limit = line.count;

        if (offset == 0) {
            line_start = start_x;
        } else if (offset == buffer->lines.count) {
            line_limit = MIN(line.count, start_x + search_query.count - 1);
        }

        int hit = find_subbytes_forward_with_options(line.data, line_limit, search_query.data, search_query.count, line_start, search_case_sensitive, search_whole_word);

        if (hit != -1) {
            apply_search_match_at(buffer, view_state, hit, y);
            update_search_counts(buffer, hit, y);
            center_cursor_in_viewport(buffer, view_state);

            return true;
        }
    }

    search_has_match          = false;
    search_match_count        = 0;
    search_match_index        = 0;
    view_state->has_selection = false;

    return false;
}

void prepare_find_session(Editor_Mode mode) {
    Buffer *buffer                = get_current_buffer();
    View_Buffer_State *view_state = get_current_view_state();

    clear_extra_cursors(view_state);
    reset_cursor_preferred_columns(view_state);

    editor_mode                    = mode;
    before_find_cursor_x           = view_state->cursor_x;
    before_find_cursor_y           = view_state->cursor_y;
    before_find_has_selection      = view_state->has_selection;
    before_find_selection_anchor_x = view_state->selection_anchor_x;
    before_find_selection_anchor_y = view_state->selection_anchor_y;
    search_origin_x                = view_state->cursor_x;
    search_origin_y                = view_state->cursor_y;

    search_query_from_selection = false;

    if (view_state->has_selection) {
        int start_x = 0;
        int start_y = 0;
        int end_x   = 0;
        int end_y   = 0;

        get_selection_range(buffer, view_state, &start_x, &start_y, &end_x, &end_y);

        if (start_y == end_y && end_x > start_x) {
            string_free(&search_query);

            search_query                = string_clone(slice(buffer->lines.data[start_y], start_x, end_x - start_x));
            search_origin_x             = start_x;
            search_origin_y             = start_y;
            search_query_from_selection = true;
        }
    }

    text_input_reset_keeping_text(&search_text_input);
}

void open_find(void) {
    prepare_find_session(MODE_FIND);
    find_match_from(search_origin_x, search_origin_y);
}

void find_next_match(void) {
    Buffer *buffer                = get_current_buffer();
    View_Buffer_State *view_state = get_current_view_state();

    if (search_query.count == 0) return;

    int next_x = view_state->cursor_x;
    int next_y = view_state->cursor_y;

    if (view_state->has_selection) {
        int start_x = 0;
        int start_y = 0;
        int end_x   = 0;
        int end_y   = 0;

        get_selection_range(buffer, view_state, &start_x, &start_y, &end_x, &end_y);

        next_x = start_x + 1;
        next_y = start_y;

        if (next_x > buffer->lines.data[next_y].count) {
            next_x = 0;
            next_y = (next_y + 1) % buffer->lines.count;
        }
    }

    find_match_from(next_x, next_y);
}

void find_previous_match(void) {
    Buffer *buffer                = get_current_buffer();
    View_Buffer_State *view_state = get_current_view_state();

    if (search_query.count == 0) return;

    int current_start_x = view_state->cursor_x;
    int current_start_y = view_state->cursor_y;

    if (view_state->has_selection) {
        int end_x = 0;
        int end_y = 0;

        get_selection_range(buffer, view_state, &current_start_x, &current_start_y, &end_x, &end_y);
    }

    int target_x = -1;
    int target_y = -1;

    for (int offset = 0; offset <= buffer->lines.count; offset++) {
        int y       = (current_start_y - offset + buffer->lines.count) % buffer->lines.count;
        String line = buffer->lines.data[y];

        if (line.count < search_query.count) continue;

        int line_start = (offset == buffer->lines.count) ? current_start_x : 0;
        int line_limit = (offset == 0) ? MIN(line.count, current_start_x + search_query.count - 1) : line.count;
        int position   = line_start;
        int best_hit   = -1;

        while (position <= line_limit - search_query.count) {
            int hit = find_subbytes_forward_with_options(line.data, line_limit, search_query.data, search_query.count, position, search_case_sensitive, search_whole_word);

            if (hit == -1) break;

            if (offset == 0 && hit >= current_start_x) break;

            best_hit = hit;
            position = hit + 1;
        }

        if (best_hit != -1) {
            target_x = best_hit;
            target_y = y;
            break;
        }
    }

    if (target_x != -1) {
        apply_search_match_at(buffer, view_state, target_x, target_y);
        update_search_counts(buffer, target_x, target_y);
        center_cursor_in_viewport(buffer, view_state);
    } else {
        search_has_match          = false;
        search_match_count        = 0;
        search_match_index        = 0;
        view_state->has_selection = false;
    }
}

void record_find_jump_operation(Buffer *buffer, View_Buffer_State *view_state) {
    if (view_state->cursor_x == before_find_cursor_x && view_state->cursor_y == before_find_cursor_y) {
        return;
    }

    bool had_selection = view_state->has_selection;
    int anchor_x       = view_state->selection_anchor_x;
    int anchor_y       = view_state->selection_anchor_y;

    record_and_apply_edit(buffer, view_state, view_state->cursor_x, view_state->cursor_y, (String) { 0 }, (String) { 0 }, before_find_cursor_x, before_find_cursor_y, view_state->cursor_x, view_state->cursor_y, BATCH_NONE, 0, 0, false);

    view_state->has_selection      = had_selection;
    view_state->selection_anchor_x = anchor_x;
    view_state->selection_anchor_y = anchor_y;
}

void close_find(void) {
    Buffer *buffer                = get_current_buffer();
    View_Buffer_State *view_state = get_current_view_state();
    editor_mode                   = MODE_NORMAL;

    record_find_jump_operation(buffer, view_state);
}

void collect_search_matches_in_buffer(Buffer *buffer, int buffer_index) {
    search_matches_truncated = false;

    for (int y = 0; y < buffer->lines.count; y++) {
        String line  = buffer->lines.data[y];
        int position = 0;

        while (position <= line.count - search_query.count) {
            int hit = find_subbytes_forward_with_options(line.data, line.count, search_query.data, search_query.count, position, search_case_sensitive, search_whole_word);

            if (hit == -1) break;

            if (search_matches.count >= MAXIMUM_FILE_SEARCH_MATCHES) {
                search_matches_truncated = true;
                return;
            }

            array_search_match_add(&search_matches, (Search_Match) {
                .buffer_index = buffer_index,
                .x            = hit,
                .y            = y,
                .length       = search_query.count,
            });

            position = hit + 1;
        }
    }
}

void collect_search_matches(Buffer *buffer) {
    search_matches.count = 0;

    if (search_query.count == 0) return;

    collect_search_matches_in_buffer(buffer, current_buffer);
}

void select_search_match_at_index(int index) {
    Buffer *buffer                = get_current_buffer();
    View_Buffer_State *view_state = get_current_view_state();
    assert(buffer->lines.count > 0);

    if (search_matches.count == 0 || index < 0 || index >= search_matches.count) {
        search_selected_index     = -1;
        search_has_match          = false;
        search_match_count        = 0;
        search_match_index        = 0;
        view_state->has_selection = false;

        reset_cursor_preferred_columns(view_state);

        int clamped_y        = MIN(MAX(0, search_origin_y), buffer->lines.count - 1);
        view_state->cursor_y = clamped_y;
        view_state->cursor_x = MIN(MAX(0, search_origin_x), buffer->lines.data[clamped_y].count);

        return;
    }

    Search_Match match    = search_matches.data[index];
    search_selected_index = index;
    search_match_count    = search_matches.count;
    search_match_index    = index + 1;

    apply_search_match_at(buffer, view_state, match.x, match.y);
}

void update_find_list_matches(void) {
    Buffer *buffer = get_current_buffer();

    collect_search_matches(buffer);
    search_maximum_location_width = 0;

    for (int i = 0; i < search_matches.count; i++) {
        int row_number = search_matches.data[i].y + 1;
        int digits     = 1;

        while (row_number >= 10) {
            row_number /= 10;
            digits     += 1;
        }

        if (digits > search_maximum_location_width) {
            search_maximum_location_width = digits;
        }
    }

    dialog_scroll_reset(&search_list_scroll);

    if (search_matches.count == 0) {
        select_search_match_at_index(-1);
        return;
    }

    int initial_index = 0;

    for (int i = 0; i < search_matches.count; i++) {
        Search_Match match = search_matches.data[i];

        if (match.y > search_origin_y || (match.y == search_origin_y && match.x >= search_origin_x)) {
            initial_index = i;
            break;
        }
    }

    select_search_match_at_index(initial_index);
}

void open_find_list(void) {
    prepare_find_session(MODE_FIND_LIST);
    update_find_list_matches();
}

void find_list_move_selection(int delta) {
    if (search_matches.count == 0) return;

    int next_index = search_selected_index;

    wrap_list_selection_index(&next_index, search_matches.count, delta);
    select_search_match_at_index(next_index);
    dialog_scroll_follow_selection(&search_list_scroll);
}

void restore_cursor_before_find(const Buffer *buffer, View_Buffer_State *view_state) {
    reset_cursor_preferred_columns(view_state);

    int clamped_y = MIN(MAX(0, before_find_cursor_y), buffer->lines.count - 1);

    view_state->cursor_y      = clamped_y;
    view_state->cursor_x      = MIN(MAX(0, before_find_cursor_x), buffer->lines.data[clamped_y].count);
    view_state->has_selection = before_find_has_selection;

    int anchor_y = MIN(MAX(0, before_find_selection_anchor_y), buffer->lines.count - 1);

    view_state->selection_anchor_y = anchor_y;
    view_state->selection_anchor_x = MIN(MAX(0, before_find_selection_anchor_x), buffer->lines.data[anchor_y].count);
}

void clear_search_list_state(void) {
    search_has_match              = false;
    search_match_count            = 0;
    search_match_index            = 0;
    search_selected_index         = -1;
    search_matches.count          = 0;
    search_matches_truncated      = false;
    search_maximum_location_width = 0;

    dialog_scroll_reset(&search_list_scroll);
}

void confirm_find_list(void) {
    Buffer *buffer                = get_current_buffer();
    View_Buffer_State *view_state = get_current_view_state();

    editor_mode = MODE_NORMAL;

    if (search_matches.count == 0 || search_selected_index < 0) {
        restore_cursor_before_find(buffer, view_state);
        clear_search_list_state();
        return;
    }

    clear_search_list_state();
    record_find_jump_operation(buffer, view_state);
    center_cursor_in_viewport(buffer, view_state);
}

void cancel_find_list(void) {
    Buffer *buffer                = get_current_buffer();
    View_Buffer_State *view_state = get_current_view_state();

    editor_mode = MODE_NORMAL;

    restore_cursor_before_find(buffer, view_state);
    clear_search_list_state();
}

typedef struct buffer_search_snapshot_line {
    int offset;
    int length;
} Buffer_Search_Snapshot_Line;

typedef struct buffer_search_snapshot_entry {
    int buffer_index;
    u8 *arena;
    s64 arena_size;
    Buffer_Search_Snapshot_Line *lines;
    int line_count;
} Buffer_Search_Snapshot_Entry;

typedef struct buffer_search_snapshot {
    atomic_int reference_count;
    Buffer_Search_Snapshot_Entry *entries;
    int entry_count;
} Buffer_Search_Snapshot;

typedef struct buffer_search_job {
    Editor_Context *context;
    u64 generation;
    String query;
    bool case_sensitive;
    bool whole_word;
    Buffer_Search_Snapshot *snapshot;
} Buffer_Search_Job;

struct search_module_state {
    atomic_uint_fast64_t active_buffer_search_generation;
    Platform_Mutex *buffer_search_result_mutex;
    bool buffer_search_has_published_result;
    u64 buffer_search_published_generation;
    Array_Search_Match buffer_search_published_matches;
    Buffer_Search_Snapshot *active_buffer_search_snapshot;
    bool find_in_buffers_in_progress;
};

#define active_buffer_search_generation (active_editor_context->search_state->active_buffer_search_generation)
#define buffer_search_result_mutex      (active_editor_context->search_state->buffer_search_result_mutex)
#define buffer_search_has_published_result (active_editor_context->search_state->buffer_search_has_published_result)
#define buffer_search_published_generation (active_editor_context->search_state->buffer_search_published_generation)
#define buffer_search_published_matches (active_editor_context->search_state->buffer_search_published_matches)
#define active_buffer_search_snapshot   (active_editor_context->search_state->active_buffer_search_snapshot)
#define find_in_buffers_in_progress     (active_editor_context->search_state->find_in_buffers_in_progress)

void populate_buffer_search_snapshot_entry(Buffer_Search_Snapshot_Entry *snapshot_entry, int buffer_index, const Buffer *buffer) {
    snapshot_entry->buffer_index = buffer_index;
    snapshot_entry->line_count   = buffer->lines.count;

    if (buffer->lines.count <= 0) return;

    s64 total_bytes = 0;

    for (int y = 0; y < buffer->lines.count; y++) {
        total_bytes += (s64)buffer->lines.data[y].count;
    }

    snapshot_entry->lines = memory_allocate_uninitialized(default_allocator, (s64)buffer->lines.count * (s64)sizeof(Buffer_Search_Snapshot_Line));

    if (total_bytes > 0) {
        snapshot_entry->arena      = memory_allocate_uninitialized(default_allocator, total_bytes);
        snapshot_entry->arena_size = total_bytes;
    }

    s64 write_offset = 0;

    for (int y = 0; y < buffer->lines.count; y++) {
        String line = buffer->lines.data[y];

        if (line.count > 0) {
            memcpy(snapshot_entry->arena + write_offset, line.data, (size_t)line.count);
        }

        snapshot_entry->lines[y] = (Buffer_Search_Snapshot_Line) {
            .offset = (int)write_offset,
            .length = line.count,
        };

        write_offset += (s64)line.count;
    }
}

Buffer_Search_Snapshot *create_buffer_search_snapshot(void) {
    if (buffers.count == 0) return NULL;

    Buffer_Search_Snapshot *snapshot = memory_allocate(default_allocator, (s64)sizeof(Buffer_Search_Snapshot));

    atomic_init(&snapshot->reference_count, 1);
    snapshot->entries = memory_allocate(default_allocator, (s64)buffers.count * (s64)sizeof(Buffer_Search_Snapshot_Entry));

    int entry_index = 0;

    if (current_buffer >= 0 && current_buffer < buffers.count) {
        populate_buffer_search_snapshot_entry(&snapshot->entries[entry_index++], current_buffer, &buffers.data[current_buffer]);
    }

    for (int buffer_index = 0; buffer_index < buffers.count; buffer_index++) {
        if (buffer_index == current_buffer) continue;

        populate_buffer_search_snapshot_entry(&snapshot->entries[entry_index++], buffer_index, &buffers.data[buffer_index]);
    }

    snapshot->entry_count = entry_index;

    return snapshot;
}

void retain_buffer_search_snapshot(Buffer_Search_Snapshot *snapshot) {
    if (!snapshot) return;
    atomic_fetch_add(&snapshot->reference_count, 1);
}

void release_buffer_search_snapshot(Buffer_Search_Snapshot *snapshot) {
    if (!snapshot) return;

    if (atomic_fetch_sub(&snapshot->reference_count, 1) != 1) return;

    for (int i = 0; i < snapshot->entry_count; i++) {
        Buffer_Search_Snapshot_Entry *snapshot_entry = &snapshot->entries[i];

        memory_free(default_allocator, snapshot_entry->arena);
        memory_free(default_allocator, snapshot_entry->lines);
    }

    memory_free(default_allocator, snapshot->entries);
    memory_free(default_allocator, snapshot);
}

void initialize_background_buffer_search(void) {
    if (buffer_search_result_mutex != NULL) return;
    buffer_search_result_mutex = platform_mutex_create();
}

void cancel_background_buffer_search(void) {
    atomic_fetch_add(&active_buffer_search_generation, 1);

    find_in_buffers_in_progress = false;

    if (buffer_search_result_mutex != NULL) {
        platform_mutex_lock(buffer_search_result_mutex);

        if (buffer_search_has_published_result) {
            array_search_match_free(&buffer_search_published_matches);
            buffer_search_has_published_result = false;
        }

        platform_mutex_unlock(buffer_search_result_mutex);
    }
}

void shutdown_background_buffer_search(void) {
    cancel_background_buffer_search();
    release_buffer_search_snapshot(active_buffer_search_snapshot);

    active_buffer_search_snapshot = NULL;

    array_search_match_free(&search_matches);

    if (buffer_search_result_mutex != NULL) {
        platform_mutex_destroy(buffer_search_result_mutex);
        buffer_search_result_mutex = NULL;
    }
}

void buffer_search_worker_procedure(void *user_data) {
    Buffer_Search_Job *job           = (Buffer_Search_Job *)user_data;
    Editor_Context *previous_context = active_editor_context;
    active_editor_context            = job->context;

    Array_Search_Match matches = { 0 };
    bool cancelled             = false;

    for (int entry_index = 0; entry_index < job->snapshot->entry_count; entry_index++) {
        if (atomic_load(&active_buffer_search_generation) != job->generation) {
            cancelled = true;
            break;
        }

        Buffer_Search_Snapshot_Entry *snapshot_entry = &job->snapshot->entries[entry_index];

        for (int y = 0; y < snapshot_entry->line_count; y++) {
            if ((y & 255) == 0 && atomic_load(&active_buffer_search_generation) != job->generation) {
                cancelled = true;
                break;
            }

            Buffer_Search_Snapshot_Line descriptor = snapshot_entry->lines[y];
            const u8 *line_bytes                   = snapshot_entry->arena ? (snapshot_entry->arena + descriptor.offset) : NULL;
            int line_length                        = descriptor.length;
            int position                           = 0;

            while (position <= line_length - job->query.count) {
                int hit = find_subbytes_forward_with_options(line_bytes, line_length, job->query.data, job->query.count, position, job->case_sensitive, job->whole_word);

                if (hit == -1) break;

                array_search_match_add(&matches, (Search_Match) {
                    .buffer_index = snapshot_entry->buffer_index,
                    .x            = hit,
                    .y            = y,
                    .length       = job->query.count,
                });

                position = hit + 1;
            }
        }

        if (cancelled) break;
    }

    if (!cancelled) {
        platform_mutex_lock(buffer_search_result_mutex);

        bool still_current = (atomic_load(&active_buffer_search_generation) == job->generation) &&
                             (!buffer_search_has_published_result || job->generation >= buffer_search_published_generation);

        if (still_current) {
            if (buffer_search_has_published_result) {
                array_search_match_free(&buffer_search_published_matches);
            }

            buffer_search_published_matches    = matches;
            buffer_search_published_generation = job->generation;
            buffer_search_has_published_result = true;

            platform_mutex_unlock(buffer_search_result_mutex);
            platform_wakeup_main_thread();
        } else {
            platform_mutex_unlock(buffer_search_result_mutex);
            array_search_match_free(&matches);
        }
    } else {
        array_search_match_free(&matches);
    }

    string_free(&job->query);
    release_buffer_search_snapshot(job->snapshot);
    free(job);

    active_editor_context = previous_context;
}

bool poll_background_buffer_search_results(void) {
    if (!buffer_search_result_mutex) return false;

    platform_mutex_lock(buffer_search_result_mutex);

    if (!buffer_search_has_published_result) {
        platform_mutex_unlock(buffer_search_result_mutex);
        return false;
    }

    Array_Search_Match published_matches = buffer_search_published_matches;
    u64 published_generation             = buffer_search_published_generation;
    buffer_search_published_matches      = (Array_Search_Match) { 0 };
    buffer_search_has_published_result   = false;

    platform_mutex_unlock(buffer_search_result_mutex);

    if (editor_mode != MODE_FIND_IN_BUFFERS || published_generation != atomic_load(&active_buffer_search_generation)) {
        array_search_match_free(&published_matches);
        return false;
    }

    array_search_match_free(&search_matches);

    search_matches              = published_matches;
    search_match_count          = search_matches.count;
    find_in_buffers_in_progress = false;

    apply_saved_search_list_position(&find_in_buffers_saved_position, search_matches.count, true, &search_selected_index, &search_list_scroll);

    if (search_matches.count > 0) {
        search_match_index = search_selected_index + 1;
        search_has_match   = true;
    } else {
        search_match_index = 0;
        search_has_match   = false;
    }

    return true;
}

void start_find_in_buffers_search(void) {
    cancel_background_buffer_search();

    if (search_query.count == 0 || active_buffer_search_snapshot == NULL) {
        clear_search_list_state();
        find_in_buffers_in_progress = false;
        return;
    }

    u64 generation              = atomic_load(&active_buffer_search_generation);
    find_in_buffers_in_progress = true;

    Buffer_Search_Job *job = memory_allocate(default_allocator, (s64)sizeof(Buffer_Search_Job));

    job->context        = active_editor_context;
    job->generation     = generation;
    job->query          = string_clone(search_query);
    job->case_sensitive = search_case_sensitive;
    job->whole_word     = search_whole_word;
    job->snapshot       = active_buffer_search_snapshot;

    retain_buffer_search_snapshot(job->snapshot);
    thread_pool_submit(&global_thread_pool, buffer_search_worker_procedure, job);
}

void update_find_in_buffers_matches(void);
void update_find_in_folder_matches(void);

void toggle_search_case_sensitive(void) {
    search_case_sensitive = !search_case_sensitive;

    if (editor_mode == MODE_FIND) {
        find_match_from(search_origin_x, search_origin_y);
    } else if (editor_mode == MODE_FIND_LIST) {
        update_find_list_matches();
    } else if (editor_mode == MODE_FIND_IN_BUFFERS) {
        update_find_in_buffers_matches();
    } else if (editor_mode == MODE_FIND_IN_FOLDER) {
        update_find_in_folder_matches();
    }
}

void toggle_search_whole_word(void) {
    search_whole_word = !search_whole_word;

    if (editor_mode == MODE_FIND) {
        find_match_from(search_origin_x, search_origin_y);
    } else if (editor_mode == MODE_FIND_LIST) {
        update_find_list_matches();
    } else if (editor_mode == MODE_FIND_IN_BUFFERS) {
        update_find_in_buffers_matches();
    } else if (editor_mode == MODE_FIND_IN_FOLDER) {
        update_find_in_folder_matches();
    }
}

void update_find_in_buffers_matches(void) {
    find_in_buffers_saved_position.restore_pending = false;
    start_find_in_buffers_search();
}

void open_find_in_buffers(void) {
    prepare_find_session(MODE_FIND_IN_BUFFERS);
    clear_search_list_state();
    prepare_saved_search_list_position(&find_in_buffers_saved_position, search_query, !search_query_from_selection);
    release_buffer_search_snapshot(active_buffer_search_snapshot);

    active_buffer_search_snapshot = create_buffer_search_snapshot();

    start_find_in_buffers_search();
}

void find_in_buffers_move_selection(int delta) {
    if (search_matches.count == 0) return;

    find_in_buffers_saved_position.restore_pending = false;

    wrap_list_selection_index(&search_selected_index, search_matches.count, delta);
    dialog_scroll_follow_selection(&search_list_scroll);

    search_match_index = search_selected_index + 1;
}

void confirm_find_in_buffers(void) {
    editor_mode = MODE_NORMAL;

    cancel_background_buffer_search();
    release_buffer_search_snapshot(active_buffer_search_snapshot);

    active_buffer_search_snapshot = NULL;

    save_search_list_position(&find_in_buffers_saved_position, search_query, search_selected_index, &search_list_scroll);

    if (search_matches.count == 0 || search_selected_index < 0 || search_selected_index >= search_matches.count) {
        clear_search_list_state();
        return;
    }

    Search_Match match = search_matches.data[search_selected_index];
    if (match.buffer_index < 0 || match.buffer_index >= buffers.count) {
        clear_search_list_state();
        return;
    }

    push_buffer_to_current_view(match.buffer_index);

    Buffer *target                = get_current_buffer();
    View_Buffer_State *view_state = get_current_view_state();
    before_find_cursor_x          = view_state->cursor_x;
    before_find_cursor_y          = view_state->cursor_y;

    apply_search_match_range(target, view_state, match.x, match.y, match.length);
    clear_search_list_state();
    record_find_jump_operation(target, view_state);
    center_cursor_in_viewport(target, view_state);
}

void cancel_find_in_buffers(void) {
    editor_mode = MODE_NORMAL;

    cancel_background_buffer_search();
    release_buffer_search_snapshot(active_buffer_search_snapshot);

    active_buffer_search_snapshot = NULL;

    save_search_list_position(&find_in_buffers_saved_position, search_query, search_selected_index, &search_list_scroll);
    clear_search_list_state();
}


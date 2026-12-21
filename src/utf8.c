bool validate_utf8_sequence(String text, int offset, int *output_byte_length);

bool is_word_codepoint(u32 codepoint) {
    if (codepoint < 0x80) {
        return (codepoint >= 'a' && codepoint <= 'z') ||
               (codepoint >= 'A' && codepoint <= 'Z') ||
               (codepoint >= '0' && codepoint <= '9') ||
               codepoint == '_';
    }

    if (codepoint == 0x00A0u || codepoint == 0x00ADu || codepoint == 0x00A7u || codepoint == 0x00B6u || codepoint == 0x00B7u) {
        return false;
    }

    if (codepoint >= 0x2000u && codepoint <= 0x206Fu) return false;
    if (codepoint >= 0x2190u && codepoint <= 0x2BFFu) return false;
    if (codepoint >= 0x2E00u && codepoint <= 0x2E7Fu) return false;
    if (codepoint >= 0x3000u && codepoint <= 0x303Fu) return false;
    if (codepoint >= 0xFE00u && codepoint <= 0xFE6Fu) return false;
    if (codepoint >= 0xFF01u && codepoint <= 0xFF0Fu) return false;
    if (codepoint >= 0xFF1Au && codepoint <= 0xFF20u) return false;
    if (codepoint >= 0xFF3Bu && codepoint <= 0xFF40u) return false;
    if (codepoint >= 0xFF5Bu && codepoint <= 0xFF65u) return false;
    if (codepoint >= 0x1F000u) return false;
    if (codepoint == 0xFFFDu)  return false;

    return true;
}

bool is_word_character(u8 byte) {
    return (byte >= 'a' && byte <= 'z') ||
           (byte >= 'A' && byte <= 'Z') ||
           (byte >= '0' && byte <= '9') ||
           byte == '_';
}

int utf8_character_byte_count(String text, int byte_index) {
    if (byte_index < 0 || byte_index >= text.count) return 0;

    u8 first_byte = text.data[byte_index];

    if (first_byte < 0x80) return 1;

    int sequence_length = 1;

    if (validate_utf8_sequence(text, byte_index, &sequence_length)) {
        return sequence_length;
    }

    return 1;
}

typedef struct unicode_codepoint_range {
    u32 first;
    u32 last;
} Unicode_Codepoint_Range;

u32 utf8_decode_codepoint(String text, int byte_index, int span) {
    if (byte_index < 0 || span <= 0 || byte_index + span > text.count) {
        return 0xFFFDu;
    }

    u8 first = text.data[byte_index];

    if (span == 1) {
        if (first >= 0x80) return 0xFFFDu;
        return (u32)first;
    }

    if (span == 2) {
        if (first < 0xC2 || first > 0xDF) return 0xFFFDu;

        u8 second = text.data[byte_index + 1];

        if ((second & 0xC0) != 0x80) return 0xFFFDu;

        return ((u32)(first & 0x1F) << 6) | (u32)(second & 0x3F);
    }

    if (span == 3) {
        if ((first & 0xF0) != 0xE0) return 0xFFFDu;

        u8 second = text.data[byte_index + 1];
        u8 third  = text.data[byte_index + 2];

        if ((second & 0xC0) != 0x80 || (third & 0xC0) != 0x80) return 0xFFFDu;
        if (first == 0xE0 && second < 0xA0) return 0xFFFDu;
        if (first == 0xED && second >= 0xA0) return 0xFFFDu;

        return ((u32)(first & 0x0F) << 12) | ((u32)(second & 0x3F) << 6) | (u32)(third & 0x3F);
    }

    if (span == 4) {
        if (first < 0xF0 || first > 0xF4) return 0xFFFDu;

        u8 second = text.data[byte_index + 1];
        u8 third  = text.data[byte_index + 2];
        u8 fourth = text.data[byte_index + 3];

        if ((second & 0xC0) != 0x80 || (third & 0xC0) != 0x80 || (fourth & 0xC0) != 0x80) return 0xFFFDu;
        if (first == 0xF0 && second < 0x90) return 0xFFFDu;
        if (first == 0xF4 && second >= 0x90) return 0xFFFDu;

        return ((u32)(first & 0x07) << 18) | ((u32)(second & 0x3F) << 12) | ((u32)(third & 0x3F) << 6) | (u32)(fourth & 0x3F);
    }

    return 0xFFFDu;
}

bool is_word_character_at(String text, int byte_index) {
    if (byte_index < 0 || byte_index >= text.count) return false;

    u8 first_byte = text.data[byte_index];

    if (first_byte < 0x80) {
        return is_word_character(first_byte);
    }

    int span      = utf8_character_byte_count(text, byte_index);
    u32 codepoint = utf8_decode_codepoint(text, byte_index, span);

    return is_word_codepoint(codepoint);
}

int clamp_utf8_byte_index(String line, int byte_index) {
    if (byte_index <= 0 || line.count <= 0) return 0;
    if (byte_index >= line.count)           return line.count;

    int clamped = byte_index;

    if ((line.data[clamped] & 0xC0) != 0x80) {
        return clamped;
    }

    int scan_back = clamped;

    while (scan_back > 0 && (line.data[scan_back] & 0xC0) == 0x80) {
        scan_back -= 1;
    }

    int span = utf8_character_byte_count(line, scan_back);

    if (scan_back + span > clamped) {
        return scan_back;
    }

    return clamped;
}

bool is_regional_indicator_codepoint(u32 codepoint) {
    return codepoint >= 0x1F1E6u && codepoint <= 0x1F1FFu;
}

bool is_utf8_zero_width_joiner(u32 codepoint) {
    return codepoint == 0x200Du;
}

bool unicode_codepoint_in_ranges(u32 codepoint, const Unicode_Codepoint_Range *ranges, int range_count) {
    int low  = 0;
    int high = range_count - 1;

    while (low <= high) {
        int middle = low + (high - low) / 2;

        if (codepoint < ranges[middle].first) {
            high = middle - 1;
        } else if (codepoint > ranges[middle].last) {
            low = middle + 1;
        } else {
            return true;
        }
    }

    return false;
}

static const Unicode_Codepoint_Range unicode_zero_width_ranges[] = {
    { 0x00AD,  0x00AD  },
    { 0x0300,  0x036F  },
    { 0x0483,  0x0489  },
    { 0x0591,  0x05BD  },
    { 0x05BF,  0x05BF  },
    { 0x05C1,  0x05C2  },
    { 0x05C4,  0x05C5  },
    { 0x05C7,  0x05C7  },
    { 0x0610,  0x061A  },
    { 0x061C,  0x061C  },
    { 0x064B,  0x065F  },
    { 0x0670,  0x0670  },
    { 0x06D6,  0x06DC  },
    { 0x06DF,  0x06E4  },
    { 0x06E7,  0x06E8  },
    { 0x06EA,  0x06ED  },
    { 0x0711,  0x0711  },
    { 0x0730,  0x074A  },
    { 0x07A6,  0x07B0  },
    { 0x07EB,  0x07F3  },
    { 0x07FD,  0x07FD  },
    { 0x0816,  0x0819  },
    { 0x081B,  0x0823  },
    { 0x0825,  0x0827  },
    { 0x0829,  0x082D  },
    { 0x0859,  0x085B  },
    { 0x08D3,  0x0902  },
    { 0x093A,  0x093A  },
    { 0x093C,  0x093C  },
    { 0x0941,  0x0948  },
    { 0x094D,  0x094D  },
    { 0x0951,  0x0957  },
    { 0x0962,  0x0963  },
    { 0x0981,  0x0981  },
    { 0x09BC,  0x09BC  },
    { 0x09C1,  0x09C4  },
    { 0x09CD,  0x09CD  },
    { 0x09E2,  0x09E3  },
    { 0x09FE,  0x09FE  },
    { 0x0E31,  0x0E31  },
    { 0x0E34,  0x0E3A  },
    { 0x0E47,  0x0E4E  },
    { 0x1160,  0x11FF  },
    { 0x1AB0,  0x1AFF  },
    { 0x1DC0,  0x1DFF  },
    { 0x200B,  0x200F  },
    { 0x202A,  0x202E  },
    { 0x2060,  0x206F  },
    { 0x20D0,  0x20FF  },
    { 0xD7B0,  0xD7FF  },
    { 0xFE00,  0xFE0F  },
    { 0xFE20,  0xFE2F  },
    { 0xFEFF,  0xFEFF  },
    { 0xFFF9,  0xFFFB  },
    { 0x101FD, 0x101FD },
    { 0x102E0, 0x102E0 },
    { 0x10A01, 0x10A03 },
    { 0x10A05, 0x10A06 },
    { 0x10A0C, 0x10A0F },
    { 0x10A38, 0x10A3A },
    { 0x10A3F, 0x10A3F },
    { 0x1D167, 0x1D169 },
    { 0x1D173, 0x1D182 },
    { 0x1D185, 0x1D18B },
    { 0x1D1AA, 0x1D1AD },
    { 0x1E000, 0x1E02A },
    { 0xE0001, 0xE007F },
    { 0xE0100, 0xE01EF },
};

static const Unicode_Codepoint_Range unicode_wide_ranges[] = {
    { 0x1100,  0x115F  },
    { 0x231A,  0x231B  },
    { 0x2329,  0x232A  },
    { 0x23E9,  0x23EC  },
    { 0x23F0,  0x23F0  },
    { 0x23F3,  0x23F3  },
    { 0x25FD,  0x25FE  },
    { 0x2614,  0x2615  },
    { 0x2648,  0x2653  },
    { 0x267F,  0x267F  },
    { 0x2693,  0x2693  },
    { 0x26A1,  0x26A1  },
    { 0x26AA,  0x26AB  },
    { 0x26BD,  0x26BE  },
    { 0x26C4,  0x26C5  },
    { 0x26CE,  0x26CE  },
    { 0x26D4,  0x26D4  },
    { 0x26EA,  0x26EA  },
    { 0x26F2,  0x26F3  },
    { 0x26F5,  0x26F5  },
    { 0x26FA,  0x26FA  },
    { 0x26FD,  0x26FD  },
    { 0x2705,  0x2705  },
    { 0x270A,  0x270B  },
    { 0x2728,  0x2728  },
    { 0x274C,  0x274C  },
    { 0x274E,  0x274E  },
    { 0x2753,  0x2755  },
    { 0x2757,  0x2757  },
    { 0x2795,  0x2797  },
    { 0x27B0,  0x27B0  },
    { 0x27BF,  0x27BF  },
    { 0x2B1B,  0x2B1C  },
    { 0x2B50,  0x2B50  },
    { 0x2B55,  0x2B55  },
    { 0x2E80,  0x303E  },
    { 0x3041,  0x33FF  },
    { 0x3400,  0x4DBF  },
    { 0x4E00,  0x9FFF  },
    { 0xA000,  0xA4CF  },
    { 0xA960,  0xA97F  },
    { 0xAC00,  0xD7A3  },
    { 0xF900,  0xFAFF  },
    { 0xFE10,  0xFE19  },
    { 0xFE30,  0xFE6F  },
    { 0xFF01,  0xFF60  },
    { 0xFFE0,  0xFFE6  },
    { 0x16FE0, 0x18DFF },
    { 0x1B000, 0x1B2FF },
    { 0x1F004, 0x1F004 },
    { 0x1F0CF, 0x1F0CF },
    { 0x1F18E, 0x1F18E },
    { 0x1F191, 0x1F19A },
    { 0x1F1E6, 0x1F1FF },
    { 0x1F200, 0x1F2FF },
    { 0x1F300, 0x1F64F },
    { 0x1F680, 0x1F6FF },
    { 0x1F900, 0x1F9FF },
    { 0x1FA70, 0x1FAFF },
    { 0x20000, 0x2FFFD },
    { 0x30000, 0x3FFFD },
};

int unicode_codepoint_display_width(u32 codepoint) {
    if (codepoint >= 0x20 && codepoint < 0x7F) return 1;
    if (codepoint < 0x80)                      return 1;

    int zero_width_count = (int)(sizeof(unicode_zero_width_ranges) / sizeof(unicode_zero_width_ranges[0]));

    if (unicode_codepoint_in_ranges(codepoint, unicode_zero_width_ranges, zero_width_count)) {
        return 0;
    }

    int wide_count = (int)(sizeof(unicode_wide_ranges) / sizeof(unicode_wide_ranges[0]));

    if (unicode_codepoint_in_ranges(codepoint, unicode_wide_ranges, wide_count)) {
        return 2;
    }

    return 1;
}

int utf8_character_display_width(String text, int byte_index, int span) {
    if (byte_index < 0 || span <= 0 || byte_index >= text.count) return 0;

    if (text.data[byte_index] < 0x80) return 1;

    return unicode_codepoint_display_width(utf8_decode_codepoint(text, byte_index, span));
}

int utf8_step_codepoint_backward(String text, int byte_index) {
    if (byte_index <= 0) return 0;

    int start = byte_index - 1;

    while (start > 0 && (text.data[start] & 0xC0) == 0x80) {
        start -= 1;
    }

    int span = utf8_character_byte_count(text, start);

    if (start + span < byte_index) {
        return byte_index - 1;
    }

    return start;
}

int previous_utf8_character_index(String text, int byte_index) {
    int index = MIN(MAX(0, byte_index), text.count);

    if (index <= 0) return 0;

    int start = utf8_step_codepoint_backward(text, index);

    for (;;) {
        int span      = utf8_character_byte_count(text, start);
        u32 codepoint = utf8_decode_codepoint(text, start, span);

        if (start > 0 && (is_utf8_zero_width_joiner(codepoint) || (span > 0 && utf8_character_display_width(text, start, span) == 0))) {
            start = utf8_step_codepoint_backward(text, start);
            continue;
        }

        if (start > 0) {
            int previous_start     = utf8_step_codepoint_backward(text, start);
            int previous_span      = utf8_character_byte_count(text, previous_start);
            u32 previous_codepoint = utf8_decode_codepoint(text, previous_start, previous_span);

            if (is_utf8_zero_width_joiner(previous_codepoint)) {
                start = previous_start;
                continue;
            }

            if (is_regional_indicator_codepoint(codepoint) && is_regional_indicator_codepoint(previous_codepoint)) {
                int regional_count = 0;
                int cursor         = start;

                while (cursor > 0) {
                    int back_start     = utf8_step_codepoint_backward(text, cursor);
                    int back_span      = utf8_character_byte_count(text, back_start);
                    u32 back_codepoint = utf8_decode_codepoint(text, back_start, back_span);

                    if (!is_regional_indicator_codepoint(back_codepoint)) break;

                    regional_count += 1;
                    cursor          = back_start;
                }

                if ((regional_count & 1) == 1) {
                    start = previous_start;
                    continue;
                }
            }
        }

        break;
    }

    return start;
}

int next_utf8_character_index(String text, int byte_index) {
    int index = MIN(MAX(0, byte_index), text.count);

    if (index >= text.count) return text.count;

    int first_span      = utf8_character_byte_count(text, index);
    u32 first_codepoint = utf8_decode_codepoint(text, index, first_span);
    int cursor          = index + first_span;

    if (is_regional_indicator_codepoint(first_codepoint) && cursor < text.count) {
        int next_span      = utf8_character_byte_count(text, cursor);
        u32 next_codepoint = utf8_decode_codepoint(text, cursor, next_span);

        if (is_regional_indicator_codepoint(next_codepoint)) {
            cursor += next_span;
        }
    }

    while (cursor < text.count) {
        int span      = utf8_character_byte_count(text, cursor);
        u32 codepoint = utf8_decode_codepoint(text, cursor, span);

        if (is_utf8_zero_width_joiner(codepoint)) {
            cursor += span;

            if (cursor < text.count) {
                int joined_span = utf8_character_byte_count(text, cursor);
                cursor         += joined_span;
            }

            continue;
        }

        if (span > 0 && utf8_character_display_width(text, cursor, span) == 0) {
            cursor += span;
            continue;
        }

        break;
    }

    return cursor;
}

bool validate_utf8_sequence(String text, int offset, int *output_byte_length) {
    if (offset < 0 || offset >= text.count) {
        if (output_byte_length) *output_byte_length = 0;
        return false;
    }

    u8 first_byte = text.data[offset];

    if (first_byte < 0x80) {
        if (output_byte_length) *output_byte_length = 1;
        return true;
    }

    if ((first_byte & 0xE0) == 0xC0) {
        if (first_byte < 0xC2 || offset + 1 >= text.count) {
            if (output_byte_length) *output_byte_length = 1;
            return false;
        }

        u8 second_byte = text.data[offset + 1];

        if ((second_byte & 0xC0) != 0x80) {
            if (output_byte_length) *output_byte_length = 1;
            return false;
        }

        if (output_byte_length) *output_byte_length = 2;
        return true;
    }

    if ((first_byte & 0xF0) == 0xE0) {
        if (offset + 2 >= text.count) {
            if (output_byte_length) *output_byte_length = 1;
            return false;
        }

        u8 second_byte = text.data[offset + 1];
        u8 third_byte  = text.data[offset + 2];

        if ((second_byte & 0xC0) != 0x80 || (third_byte & 0xC0) != 0x80) {
            if (output_byte_length) *output_byte_length = 1;
            return false;
        }

        if (first_byte == 0xE0 && second_byte < 0xA0) {
            if (output_byte_length) *output_byte_length = 1;
            return false;
        }

        if (first_byte == 0xED && second_byte >= 0xA0) {
            if (output_byte_length) *output_byte_length = 1;
            return false;
        }

        if (output_byte_length) *output_byte_length = 3;
        return true;
    }

    if ((first_byte & 0xF8) == 0xF0) {
        if (first_byte > 0xF4 || offset + 3 >= text.count) {
            if (output_byte_length) *output_byte_length = 1;
            return false;
        }

        u8 second_byte = text.data[offset + 1];
        u8 third_byte  = text.data[offset + 2];
        u8 fourth_byte = text.data[offset + 3];

        if ((second_byte & 0xC0) != 0x80 || (third_byte & 0xC0) != 0x80 || (fourth_byte & 0xC0) != 0x80) {
            if (output_byte_length) *output_byte_length = 1;
            return false;
        }

        if ((first_byte == 0xF0 && second_byte < 0x90) || (first_byte == 0xF4 && second_byte >= 0x90)) {
            if (output_byte_length) *output_byte_length = 1;
            return false;
        }

        if (output_byte_length) *output_byte_length = 4;
        return true;
    }

    if (output_byte_length) *output_byte_length = 1;
    return false;
}


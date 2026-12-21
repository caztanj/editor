typedef enum {
    RENDER_STYLE_NORMAL,
    RENDER_STYLE_DIM,
    RENDER_STYLE_INVERTED,
    RENDER_STYLE_DIM_INVERTED,
    RENDER_STYLE_GUTTER,
    RENDER_STYLE_DIVIDER,
    RENDER_STYLE_SELECTION,
    RENDER_STYLE_MATCHING_BRACKET,
    RENDER_STYLE_SECONDARY_CURSOR,
    RENDER_STYLE_CURRENT_LINE,
    RENDER_STYLE_CURRENT_LINE_GUTTER,
    RENDER_STYLE_INDENT_GUIDE,
    RENDER_STYLE_STATUS_BAR_ACTIVE,
    RENDER_STYLE_STATUS_BAR_INACTIVE,
    RENDER_STYLE_DIALOG_BACKGROUND,
    RENDER_STYLE_DIALOG_BORDER,
    RENDER_STYLE_DIALOG_SELECTED,
    RENDER_STYLE_DIALOG_TITLE,
    RENDER_STYLE_DIALOG_MUTED,
    RENDER_STYLE_DIALOG_SCROLLBAR,
    RENDER_STYLE_DIALOG_SHADOW,
    RENDER_STYLE_SYNTAX_COMMENT,
    RENDER_STYLE_SYNTAX_STRING,
    RENDER_STYLE_SYNTAX_NUMBER,
    RENDER_STYLE_SYNTAX_KEYWORD,
    RENDER_STYLE_SYNTAX_TYPE,
    RENDER_STYLE_SYNTAX_PREPROCESSOR,
    RENDER_STYLE_GIT_ADDED,
    RENDER_STYLE_GIT_MODIFIED,
    RENDER_STYLE_GIT_DELETED,
    RENDER_STYLE_COUNT,
} Render_Style;

_Static_assert(RENDER_STYLE_COUNT <= 256, "Render_Style must fit in u8");

typedef enum {
    THEME_COLOR_DEFAULT = 0,
    THEME_COLOR_ANSI,
    THEME_COLOR_RGB,
} Theme_Color_Kind;

typedef struct theme_color {
    u8 kind;
    u8 ansi_code;
    u8 red;
    u8 green;
    u8 blue;
} Theme_Color;

typedef struct theme_style {
    Theme_Color foreground;
    Theme_Color background;
    bool bold;
    bool dim;
    bool inverted;
} Theme_Style;

typedef struct theme {
    const char *name;
    const char *label;
    Theme_Style styles[RENDER_STYLE_COUNT];
} Theme;

#define THEME_COLOR_NONE                                          { THEME_COLOR_DEFAULT, 0,      0,           0,             0            }
#define THEME_COLOR_ANSI_CODE(code)                               { THEME_COLOR_ANSI,    (code), 0,           0,             0            }
#define THEME_COLOR_RGB_VALUE(red_value, green_value, blue_value) { THEME_COLOR_RGB,     0,      (red_value), (green_value), (blue_value) }

#include "default.c"
#include "gruber_darker.c"
#include "catppuccin_mocha.c"
#include "tokyo_night.c"
#include "gruvbox_dark.c"
#include "nord.c"
#include "rose_pine.c"
#include "kanagawa.c"
#include "one_dark.c"
#include "dracula.c"
#include "catppuccin_latte.c"
#include "solarized_light.c"
#include "gruvbox_light.c"
#include "github_light.c"

const Theme *const themes[] = {
    &default_theme,
    &gruber_darker_theme,
    &catppuccin_mocha_theme,
    &tokyo_night_theme,
    &gruvbox_dark_theme,
    &nord_theme,
    &rose_pine_theme,
    &kanagawa_theme,
    &one_dark_theme,
    &dracula_theme,
    &catppuccin_latte_theme,
    &solarized_light_theme,
    &gruvbox_light_theme,
    &github_light_theme,
};

const int theme_count = (int)(sizeof(themes) / sizeof(themes[0]));

bool theme_colors_equal(Theme_Color left, Theme_Color right) {
    if (left.kind != right.kind)       return false;
    if (left.kind == THEME_COLOR_ANSI) return left.ansi_code == right.ansi_code;

    if (left.kind == THEME_COLOR_RGB) {
        return left.red == right.red && left.green == right.green && left.blue == right.blue;
    }

    return true;
}

bool theme_styles_equal(Theme_Style left, Theme_Style right) {
    return left.bold == right.bold && left.dim == right.dim && left.inverted == right.inverted && theme_colors_equal(left.foreground, right.foreground) && theme_colors_equal(left.background, right.background);
}

int find_theme_index_by_name(String name) {
    for (int theme_index = 0; theme_index < theme_count; theme_index++) {
        const char *theme_name = themes[theme_index]->name;
        int length             = (int)strlen(theme_name);

        if (name.count != length) continue;

        bool matched = true;

        for (int i = 0; i < length; i++) {
            char left  = (char)name.data[i];
            char right = theme_name[i];

            if (left >= 'A' && left <= 'Z')    left = (char)(left - 'A' + 'a');
            if (right >= 'A' && right <= 'Z') right = (char)(right - 'A' + 'a');

            if (left != right) {
                matched = false;
                break;
            }
        }

        if (matched) return theme_index;
    }

    return -1;
}

typedef struct theme_rgb_color {
    u8 red;
    u8 green;
    u8 blue;
} Theme_Rgb_Color;

typedef struct theme_resolved_style {
    Theme_Rgb_Color foreground;
    Theme_Rgb_Color background;
    bool bold;
    bool dim;
} Theme_Resolved_Style;

Theme_Rgb_Color theme_color_to_rgb(Theme_Color color, bool is_background) {
    if (color.kind == THEME_COLOR_RGB) {
        return (Theme_Rgb_Color) { color.red, color.green, color.blue };
    }

    static const Theme_Rgb_Color ansi_palette[16] = {
        {  24,  24,  24 },
        { 205,  49,  49 },
        {  13, 188, 121 },
        { 229, 229,  16 },
        {  36, 114, 200 },
        { 188,  63, 188 },
        {  17, 168, 205 },
        { 229, 229, 229 },
        { 102, 102, 102 },
        { 241,  76,  76 },
        {  35, 209, 139 },
        { 245, 245,  67 },
        {  59, 142, 234 },
        { 214, 112, 214 },
        {  41, 184, 219 },
        { 255, 255, 255 },
    };

    if (color.kind == THEME_COLOR_ANSI) {
        int code = (int)color.ansi_code;

        if (code >= 30 && code <= 37)  return ansi_palette[code - 30];
        if (code >= 40 && code <= 47)  return ansi_palette[code - 40];
        if (code >= 90 && code <= 97)  return ansi_palette[8 + (code - 90)];
        if (code >= 100 && code <= 107) return ansi_palette[8 + (code - 100)];
    }

    if (is_background) {
        return (Theme_Rgb_Color) { 24, 24, 24 };
    }

    return (Theme_Rgb_Color) { 228, 228, 239 };
}

Theme_Style theme_resolve_layered_style(const Theme *theme, Render_Style style, bool has_background_style, Render_Style background_style, bool line_highlighted) {
    if (!theme) {
        theme = &default_theme;
    }

    Render_Style resolved_style_index = (style < RENDER_STYLE_COUNT) ? style : RENDER_STYLE_NORMAL;
    Theme_Style resolved              = theme->styles[resolved_style_index];

    if (has_background_style) {
        Render_Style resolved_background_index = (background_style < RENDER_STYLE_COUNT) ? background_style : RENDER_STYLE_NORMAL;
        Theme_Style background_theme_style     = theme->styles[resolved_background_index];

        resolved.background = background_theme_style.background;

        if (background_theme_style.inverted) {
            resolved.inverted = true;
        }
    }

    if (line_highlighted) {
        resolved.background = theme->styles[RENDER_STYLE_CURRENT_LINE].background;
    }

    return resolved;
}

Theme_Resolved_Style theme_convert_style_to_rgb(Theme_Style resolved) {
    Theme_Rgb_Color foreground = theme_color_to_rgb(resolved.foreground, false);
    Theme_Rgb_Color background = theme_color_to_rgb(resolved.background, true);

    if (resolved.inverted) {
        Theme_Rgb_Color temporary_color = foreground;
        foreground                      = background;
        background                      = temporary_color;
    }

    if (resolved.dim) {
        foreground.red   = (u8)(((int)foreground.red + (int)background.red) / 2);
        foreground.green = (u8)(((int)foreground.green + (int)background.green) / 2);
        foreground.blue  = (u8)(((int)foreground.blue + (int)background.blue) / 2);
    }

    return (Theme_Resolved_Style) {
        .foreground = foreground,
        .background = background,
        .bold       = resolved.bold,
        .dim        = resolved.dim,
    };
}

struct theme_cache_state {
    const Theme *cached_resolved_pointer;
    Theme_Resolved_Style cached_resolved_styles[RENDER_STYLE_COUNT];
};

#define theme_cached_resolved_pointer (active_editor_context->theme_cache->cached_resolved_pointer)
#define theme_cached_resolved_styles  (active_editor_context->theme_cache->cached_resolved_styles)

void theme_ensure_resolved_cache(const Theme *theme) {
    const Theme *effective_theme = theme ? theme : &default_theme;

    if (theme_cached_resolved_pointer == effective_theme) return;

    for (int i = 0; i < RENDER_STYLE_COUNT; i++) {
        theme_cached_resolved_styles[i] = theme_convert_style_to_rgb(effective_theme->styles[i]);
    }

    theme_cached_resolved_pointer = effective_theme;
}

Theme_Resolved_Style theme_get_cached_resolved_style(const Theme *theme, Render_Style style) {
    theme_ensure_resolved_cache(theme);

    Render_Style resolved_style_index = (style < RENDER_STYLE_COUNT) ? style : RENDER_STYLE_NORMAL;

    return theme_cached_resolved_styles[resolved_style_index];
}

Theme_Resolved_Style theme_resolve_style_rgb(const Theme *theme, Render_Style style, bool has_background_style, Render_Style background_style, bool line_highlighted) {
    if (!has_background_style && !line_highlighted) {
        return theme_get_cached_resolved_style(theme, style);
    }

    Theme_Style resolved = theme_resolve_layered_style(theme, style, has_background_style, background_style, line_highlighted);

    return theme_convert_style_to_rgb(resolved);
}

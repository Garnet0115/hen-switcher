// gui_part.h - software-rendered GUI (adapted from gh-updater).
// libounce Framebuffer linear mode, 1920x1080 RGBA8888, embedded
// Noto Sans CJK JP bitmap font at exact sizes (no scaling blur).
// Included once from main.c; needs log_line() declared before it.
#ifndef HEN_SWITCHER_GUI_PART_H
#define HEN_SWITCHER_GUI_PART_H
#include "font_data.h"
#include <zlib.h>
#define GUI_W 1920
#define GUI_H 1080

// Palette: deep ink background, layered cards, Nintendo-red accent.
#define COL_BG        RGBA8_MAXALPHA(0x0b, 0x0e, 0x14)
#define COL_BG2       RGBA8_MAXALPHA(0x10, 0x14, 0x1f)
#define COL_CARD      RGBA8_MAXALPHA(0x1a, 0x21, 0x31)
#define COL_CARD_HI   RGBA8_MAXALPHA(0x23, 0x2d, 0x42)
#define COL_LINE      RGBA8_MAXALPHA(0x2c, 0x37, 0x4f)
#define COL_TEXT      RGBA8_MAXALPHA(0xf2, 0xf5, 0xfa)
#define COL_SUB       RGBA8_MAXALPHA(0x9a, 0xa7, 0xbd)
#define COL_FAINT     RGBA8_MAXALPHA(0x64, 0x72, 0x8a)
#define COL_ACCENT    RGBA8_MAXALPHA(0xe6, 0x00, 0x12)
#define COL_ACCENT2   RGBA8_MAXALPHA(0xff, 0x3b, 0x47)
#define COL_GREEN     RGBA8_MAXALPHA(0x2e, 0xc4, 0x6b)
#define COL_AMBER     RGBA8_MAXALPHA(0xf5, 0xa6, 0x23)
#define COL_BLUE      RGBA8_MAXALPHA(0x3d, 0x9b, 0xf5)
#define COL_ORANGE    RGBA8_MAXALPHA(0xf5, 0x7d, 0x1f)
#define COL_PURPLE    RGBA8_MAXALPHA(0x9b, 0x6b, 0xf5)
#define COL_GRAY      RGBA8_MAXALPHA(0x7a, 0x85, 0x94)
#define COL_WHITE     RGBA8_MAXALPHA(0xff, 0xff, 0xff)
#define COL_BLACK     RGBA8_MAXALPHA(0x00, 0x00, 0x00)

static Framebuffer g_fb;
static bool g_gui = false;
static uint32_t* g_px = NULL;   // current frame pixels
static u32 g_stride = 0;        // bytes per row

static bool gui_init(void) {
    Result rc = framebufferCreate(&g_fb, nwindowGetDefault(),
                                  GUI_W, GUI_H,
                                  PIXEL_FORMAT_RGBA_8888, 2);
    if (R_FAILED(rc)) {
        log_line("gui: framebufferCreate failed (0x%x)", rc);
        return false;
    }
    rc = framebufferMakeLinear(&g_fb);
    if (R_FAILED(rc)) {
        log_line("gui: framebufferMakeLinear failed (0x%x)", rc);
        framebufferClose(&g_fb);
        return false;
    }
    hidInitializeTouchScreen();
    g_gui = true;
    log_line("gui: framebuffer %dx%d linear ready", GUI_W, GUI_H);
    return true;
}

static void gui_exit(void) {
    if (g_gui) {
        framebufferClose(&g_fb);
        g_gui = false;
    }
}

// Begin a frame. Returns false if the display is not ready; the
// caller should still poll input and retry next loop.
static bool gui_begin(void) {
    if (!g_gui)
        return false;
    g_px = (uint32_t*)framebufferBegin(&g_fb, &g_stride);
    return g_px != NULL;
}

static void gui_end(void) {
    if (g_gui && g_px) {
        framebufferEnd(&g_fb);
        g_px = NULL;
    }
}

static inline void gui_pixel(int x, int y, uint32_t color) {
    if ((unsigned)x < GUI_W && (unsigned)y < GUI_H)
        g_px[y * (g_stride / 4) + x] = color;
}

static void gui_fill_rect(int x, int y, int w, int h, uint32_t color) {
    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = x + w > GUI_W ? GUI_W : x + w;
    int y1 = y + h > GUI_H ? GUI_H : y + h;
    for (int yy = y0; yy < y1; yy++) {
        uint32_t* row = g_px + yy * (g_stride / 4);
        for (int xx = x0; xx < x1; xx++)
            row[xx] = color;
    }
}

// Alpha-blend a color over the current pixel (a: 0..255).
static inline void gui_blend_pixel(int x, int y, uint32_t color, int a) {
    if ((unsigned)x >= GUI_W || (unsigned)y >= GUI_H || a <= 0)
        return;
    uint32_t* p = &g_px[y * (g_stride / 4) + x];
    if (a >= 255) {
        *p = color;
        return;
    }
    uint32_t dst = *p;
    int ia = 255 - a;
    int r = ((int)(color & 0xff) * a + (int)(dst & 0xff) * ia) / 255;
    int g = ((int)((color >> 8) & 0xff) * a +
             (int)((dst >> 8) & 0xff) * ia) / 255;
    int b = ((int)((color >> 16) & 0xff) * a +
             (int)((dst >> 16) & 0xff) * ia) / 255;
    *p = RGBA8_MAXALPHA(r, g, b);
}

static void gui_fill_circle(int cx, int cy, int r, uint32_t color) {
    for (int y = -r; y <= r; y++) {
        int dx = 0;
        while ((dx + 1) * (dx + 1) + y * y <= r * r)
            dx++;
        gui_fill_rect(cx - dx, cy + y, dx * 2 + 1, 1, color);
    }
}

// Rounded rectangle fill (radius clamped to half the smaller side).
static void gui_round_rect(int x, int y, int w, int h, int r,
                           uint32_t color) {
    if (r > w / 2) r = w / 2;
    if (r > h / 2) r = h / 2;
    if (r <= 0) {
        gui_fill_rect(x, y, w, h, color);
        return;
    }
    gui_fill_rect(x + r, y, w - 2 * r, h, color);
    gui_fill_rect(x, y + r, r, h - 2 * r, color);
    gui_fill_rect(x + w - r, y + r, r, h - 2 * r, color);
    gui_fill_circle(x + r, y + r, r, color);
    gui_fill_circle(x + w - r - 1, y + r, r, color);
    gui_fill_circle(x + r, y + h - r - 1, r, color);
    gui_fill_circle(x + w - r - 1, y + h - r - 1, r, color);
}

// Rounded rectangle outline, 2px.
static void gui_round_outline(int x, int y, int w, int h, int r,
                              uint32_t color) {
    for (int i = 0; i < 2; i++) {
        int xx = x + i, yy = y + i, ww = w - 2 * i, hh = h - 2 * i;
        int rr = r - i > 0 ? r - i : 0;
        // Top and bottom edges.
        gui_fill_rect(xx + rr, yy, ww - 2 * rr, 1, color);
        gui_fill_rect(xx + rr, yy + hh - 1, ww - 2 * rr, 1, color);
        // Left and right edges.
        gui_fill_rect(xx, yy + rr, 1, hh - 2 * rr, color);
        gui_fill_rect(xx + ww - 1, yy + rr, 1, hh - 2 * rr, color);
        // Corners: ring pixels between r-1 and r.
        for (int cy = -rr; cy <= 0; cy++) {
            for (int cx = -rr; cx <= 0; cx++) {
                int d2 = cx * cx + cy * cy;
                if (d2 <= rr * rr && d2 > (rr - 1) * (rr - 1)) {
                    gui_pixel(xx + rr + cx, yy + rr + cy, color);
                    gui_pixel(xx + ww - rr - 1 - cx, yy + rr + cy, color);
                    gui_pixel(xx + rr + cx, yy + hh - rr - 1 - cy, color);
                    gui_pixel(xx + ww - rr - 1 - cx,
                              yy + hh - rr - 1 - cy, color);
                }
            }
        }
    }
}

// ------------------------------------------------------------- text
#define GUI_FONT_SIZES 6
typedef struct {
    int size;
    int baseline;
    const FontGlyph* glyphs;
    int glyph_count;
    int atlas_w, atlas_h;
    unsigned char* atlas; // 4-bit packed, owned
} LoadedFace;
static LoadedFace g_faces[GUI_FONT_SIZES];

static bool gui_font_load(void) {
    const FontDef* def = &FONT_DEFS[0];
    for (int i = 0; i < GUI_FONT_SIZES && i < def->face_count; i++) {
        const FontFaceDef* fd = &def->faces[i];
        LoadedFace* f = &g_faces[i];
        f->atlas = malloc(fd->raw_len);
        if (!f->atlas) return false;
        uLongf dest_len = fd->raw_len;
        if (uncompress(f->atlas, &dest_len, fd->comp, fd->comp_len) != Z_OK ||
            dest_len != fd->raw_len) {
            log_line("font: inflate failed for size %d", fd->size);
            return false;
        }
        f->size = fd->size;
        f->baseline = fd->baseline;
        f->glyphs = fd->glyphs;
        f->glyph_count = fd->glyph_count;
        f->atlas_w = fd->atlas_w;
        f->atlas_h = fd->atlas_h;
    }
    return true;
}

static const LoadedFace* gui_face(int size, bool fallback) {
    (void)fallback;
    const LoadedFace* best = &g_faces[0];
    for (int i = 0; i < GUI_FONT_SIZES; i++) {
        if (g_faces[i].size == size) return &g_faces[i];
        if (abs(g_faces[i].size - size) < abs(best->size - size))
            best = &g_faces[i];
    }
    return best;
}

static uint32_t utf8_next(const char** pp) {
    const unsigned char* p = (const unsigned char*)*pp;
    uint32_t cp;
    int extra;
    if (*p < 0x80) { cp = *p; extra = 0; }
    else if ((*p & 0xe0) == 0xc0) { cp = *p & 0x1f; extra = 1; }
    else if ((*p & 0xf0) == 0xe0) { cp = *p & 0x0f; extra = 2; }
    else if ((*p & 0xf8) == 0xf0) { cp = *p & 0x07; extra = 3; }
    else { *pp += 1; return 0xfffd; }
    for (int i = 1; i <= extra; i++) {
        if ((p[i] & 0xc0) != 0x80) {
            *pp += 1;
            return 0xfffd;
        }
        cp = (cp << 6) | (p[i] & 0x3f);
    }
    *pp += extra + 1;
    return cp;
}

static const FontGlyph* face_find(const LoadedFace* face, uint32_t cp) {
    int lo = 0, hi = face->glyph_count - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (face->glyphs[mid].cp == cp)
            return &face->glyphs[mid];
        if (face->glyphs[mid].cp < cp)
            lo = mid + 1;
        else
            hi = mid - 1;
    }
    return NULL;
}

// Width of UTF-8 text at an exact baked size (integer advances).
static int gui_text_width(const char* text, int size) {
    const LoadedFace* face = gui_face(size, false);
    const LoadedFace* fb = gui_face(size, true);
    int w = 0;
    const char* p = text;
    while (*p) {
        uint32_t cp = utf8_next(&p);
        const FontGlyph* g = face_find(face, cp);
        if (!g)
            g = face_find(fb, cp);
        w += g ? g->advance : size / 2;
    }
    return w;
}

// Draw UTF-8 text with (x, y) as the top-left of the line box.
// 1:1 texel copy at integer positions. Returns x after the text.
// Pixels are clipped to [clip_x0, clip_x1) when clip_x1 > clip_x0
// (per-glyph, per-pixel: a glyph straddling the edge is cut, not
// dropped whole), which is what the marquee row drawing uses.
static int gui_text_ex(int x, int y, int size, uint32_t color,
                       const char* text, int clip_x0, int clip_x1) {
    const LoadedFace* face = gui_face(size, false);
    const LoadedFace* fb = gui_face(size, true);
    int baseline = y + face->baseline;
    int cx = x;
    const char* p = text;
    while (*p) {
        uint32_t cp = utf8_next(&p);
        const LoadedFace* src = face;
        const FontGlyph* g = face_find(face, cp);
        if (!g) {
            g = face_find(fb, cp);
            src = fb;
        }
        if (!g) {
            int bw = size / 2, bh = size * 3 / 4;
            if (clip_x1 <= clip_x0 ||
                (cx + 2 >= clip_x0 && cx + 2 + bw <= clip_x1))
                gui_round_outline(cx + 2, baseline - bh, bw, bh, 3,
                                  color);
            cx += size / 2;
            continue;
        }
        if (g->w && g->h && src->atlas) {
            int dx = cx + g->bearing_x;
            int dy = baseline - g->bearing_y;
            for (int yy = 0; yy < g->h; yy++) {
                size_t row = (size_t)(g->y + yy) * src->atlas_w + g->x;
                for (int xx = 0; xx < g->w; xx++) {
                    size_t idx = row + xx;
                    unsigned char byte = src->atlas[idx / 2];
                    int v = (idx & 1) ? (byte & 0x0f) : (byte >> 4);
                    if (v && (clip_x1 <= clip_x0 ||
                              (dx + xx >= clip_x0 &&
                               dx + xx < clip_x1)))
                        gui_blend_pixel(dx + xx, dy + yy, color, v * 17);
                }
            }
        }
        cx += g->advance;
    }
    return cx;
}

static int gui_text(int x, int y, int size, uint32_t color,
                    const char* text) {
    return gui_text_ex(x, y, size, color, text, 0, 0);
}

// Draw text clipped to max_w pixels, with an ellipsis when cut.
static void gui_text_clip(int x, int y, int size, uint32_t color,
                          const char* text, int max_w) {
    if (gui_text_width(text, size) <= max_w) {
        gui_text(x, y, size, color, text);
        return;
    }
    char buf[512];
    snprintf(buf, sizeof(buf), "%s", text);
    // Drop trailing UTF-8 characters until it fits with "…".
    while (buf[0] && gui_text_width(buf, size) +
                          gui_text_width("…", size) > max_w) {
        size_t n = strlen(buf);
        n--;
        while (n > 0 && (buf[n] & 0xc0) == 0x80)
            n--;
        buf[n] = '\0';
    }
    int end = gui_text(x, y, size, color, buf);
    gui_text(end, y, size, color, "…");
}

// List-row text with horizontal marquee for the selected row.
// Text that fits is drawn as-is. Non-selected rows, and the
// selected row during the start rest, are ellipsis-truncated.
// While scrolling, the full text is drawn shifted left by the
// marquee offset (logic.h marquee_eval) and clipped per-pixel to
// [x, x + max_w), so the end of the text is revealed inside the
// row. elapsed_ms is time since the selection settled on this
// row; the caller resets it when the selection changes. Only the
// selected row animates, and screens already redraw + poll input
// every frame, so no extra timer is needed. max_w must already
// exclude any badge/tag area to the right of the text.
static void gui_text_marquee(int x, int y, int size, uint32_t color,
                             const char* text, int max_w,
                             bool selected, long long elapsed_ms) {
    int text_w = gui_text_width(text, size);
    if (text_w <= max_w) {
        gui_text(x, y, size, color, text);
        return;
    }
    if (!selected) {
        gui_text_clip(x, y, size, color, text, max_w);
        return;
    }
    MarqueeState ms = marquee_eval(elapsed_ms, text_w, max_w);
    if (!ms.scrolling) {
        gui_text_clip(x, y, size, color, text, max_w);
        return;
    }
    gui_text_ex(x - ms.offset, y, size, color, text, x, x + max_w);
}

// Word-wrap plain text (ASCII spaces and explicit \n; long words and
// Japanese runs break by character) into a box. Returns lines drawn.
static int gui_text_wrap(int x, int y, int size, uint32_t color,
                         const char* text, int max_w, int line_h,
                         int max_lines) {
    int lines = 0;
    const char* p = text;
    while (*p && lines < max_lines) {
        // Build one line.
        char line[1024];
        size_t used = 0;
        line[0] = '\0';
        const char* q = p;
        const char* last_break = NULL;
        size_t last_break_used = 0;
        while (*q && *q != '\n') {
            const char* char_start = q;
            uint32_t cp = utf8_next(&q);
            size_t char_len = (size_t)(q - char_start);
            if (used + char_len + 1 >= sizeof(line))
                break;
            memcpy(line + used, char_start, char_len);
            used += char_len;
            line[used] = '\0';
            if (cp == ' ') {
                last_break = q;
                last_break_used = used;
            }
            if (gui_text_width(line, size) > max_w) {
                if (last_break && last_break_used > 1) {
                    // Break at the last space.
                    line[last_break_used - 1] = '\0';
                    q = last_break;
                } else {
                    // Break before this character.
                    used -= char_len;
                    line[used] = '\0';
                    q = char_start;
                    if (used == 0) { // single char wider than box
                        memcpy(line, char_start, char_len);
                        line[char_len] = '\0';
                        q = char_start + char_len;
                    }
                }
                break;
            }
        }
        gui_text(x, y + lines * line_h, size, color, line);
        lines++;
        p = q;
        while (*p == ' ')
            p++;
        if (*p == '\n')
            p++;
    }
    return lines;
}

// ------------------------------------------------------------ widgets

// Pill badge with centered text. Returns its width.
static int gui_badge(int x, int y, const char* text, uint32_t bg,
                     uint32_t fg) {
    int size = 26;
    int w = gui_text_width(text, size) + 36;
    int h = 42;
    gui_round_rect(x, y, w, h, h / 2, bg);
    gui_text(x + 18, y + (h - size) / 2 - 2, size, fg, text);
    return w;
}

// Footer button hint: key cap circle + label. Returns width used.
static int gui_hint(int x, int y, const char* key, const char* label) {
    int r = 24;
    gui_fill_circle(x + r, y + r, r, COL_CARD_HI);
    gui_round_outline(x, y, r * 2, r * 2, r, COL_LINE);
    int kw = gui_text_width(key, 26);
    gui_text(x + r - kw / 2, y + r - 15, 26, COL_TEXT, key);
    int lw = gui_text(x + r * 2 + 14, y + r - 16, 30, COL_SUB, label);
    return (lw - x) + 44;
}

#endif // HEN_SWITCHER_GUI_PART_H

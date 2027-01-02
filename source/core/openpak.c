// OpenPak icons on the 2on1 HOME menu (see openpak.h).
//
// qlaunch_brand.bin (OPQB v3+): "OPQB", u32 version (>= 3), u32 flags, u32 CRC-32 of [16..end);
// then the eShop icon (left half of a mirrored 40x40 picture, 20x40 BC4), Community icon (40x40
// BC1 on the hub background colour), two 64-byte labels, and optional RGBA colours (lhub_bg_rgba,
// lhub_fx_rgba). Later versions append new fields at the end. Both icons are block-linear with a
// block height of one GOB.
// v4 also carries the Rewards star for the GameShare button: after the v3 data (49372 bytes) a
// mirrored 40x32 picture (20x32 BC4), a 64-byte label and an RGBA colour (flag bit 7).
// Since Switch Patcher 0.8.0 (flag bit 8) the Community icon is the Chat icon: BC1 with transparent
// pixels instead of a background, on a button that keeps the HOME menu's own colour.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <zlib.h>
#include "openpak.h"
#include "sarc.h"
#include "tex.h"
#include "yaz0.h"

enum { SHOP_OFF = 16, SHOP_SIZE = 1024, HUB_OFF = SHOP_OFF + SHOP_SIZE, HUB_SIZE = 2048,
       MIN_BRAND_SIZE = HUB_OFF + HUB_SIZE, MAX_BRAND_SIZE = 256 * 1024,
       BG_OFF = HUB_OFF + HUB_SIZE + 64 + 64, FX_OFF = BG_OFF + 4, COLORS_END = FX_OFF + 4,
       STAR_OFF = 49372, STAR_SIZE = 512, STAR_FG_OFF = STAR_OFF + STAR_SIZE + 64, STAR_END = STAR_FG_OFF + 4,
       HAS_SHOP = 1, HAS_HUB = 2, HAS_COLORS = 1 << 4, HAS_STAR = 1 << 7, THEME_CHAT = 1 << 8, FMT_BC3 = 0x1c, FMT_BC4 = 0x1d };

// a: the shape (mask), rgb: its colours (Community only).
typedef struct { uint8_t a[40 * 40], rgb[3][40 * 40]; } Icon;

// Fallback colours when HAS_COLORS is absent from the blob.
static const uint8_t DEF_FX[3] = {0x53, 0xd3, 0xc4}, DEF_BG[3] = {0x10, 0x28, 0x3a}, WHITE[3] = {0xff, 0xff, 0xff},
                     BLACK[3] = {0, 0, 0};

static void read_shop(const uint8_t *src, Icon *ic) {
    uint8_t lin[5 * 10 * 8], half[20 * 40];
    deswizzle(src, SHOP_SIZE, lin, 5, 10, 8, 1);
    bc4_decode_image(lin, 20, 40, half);
    for (int y = 0; y < 40; y++)
        for (int x = 0; x < 20; x++) ic->a[y * 40 + x] = ic->a[y * 40 + 39 - x] = half[y * 20 + x];
}

// The emblem as a one-colour mask: how far a pixel is from the background colour. Without a
// background (bg NULL) the mask is the picture's own transparency, and transparent pixels are black.
static void read_hub(const uint8_t *src, const uint8_t *bg, Icon *ic) {
    uint8_t lin[10 * 10 * 8], rgb[16][3];
    deswizzle(src, HUB_SIZE, lin, 10, 10, 8, 1);
    for (int b = 0; b < 100; b++) {
        const uint8_t *in = lin + 8 * b;
        bc1_decode_block(in, rgb);
        for (int p = 0; p < 16; p++) {
            if (!bg) {
                bool clear = rd16le(in) <= rd16le(in + 2) && (in[4 + p / 4] >> (p % 4 * 2) & 3) == 3;
                int at = (b / 10 * 4 + p / 4) * 40 + b % 10 * 4 + p % 4;
                ic->a[at] = clear ? 0 : 255;
                for (int c = 0; c < 3; c++) ic->rgb[c][at] = clear ? 0 : rgb[p][c];
                continue;
            }
            int dr = abs(rgb[p][0] - bg[0]), dg = abs(rgb[p][1] - bg[1]), db = abs(rgb[p][2] - bg[2]);
            int d = dr > dg ? dr : dg;
            if (db > d) d = db;
            d = d < 12 ? 0 : d * 255 / 160;
            int at = (b / 10 * 4 + p / 4) * 40 + b % 10 * 4 + p % 4;
            ic->a[at] = d > 255 ? 255 : d;
            for (int c = 0; c < 3; c++) ic->rgb[c][at] = rgb[p][c];
        }
    }
}

// The two colours of a picture without a background: that of its first drawn pixel, and the drawn
// colour farthest from it.
static void hub_marks(const Icon *ic, uint8_t m[2][3]) {
    int first = -1, far = -1;
    memset(m, 0, 6);
    for (int i = 0; i < 40 * 40; i++) {
        if (!ic->a[i]) continue;
        if (first < 0) {
            first = i;
            for (int c = 0; c < 3; c++) m[0][c] = m[1][c] = ic->rgb[c][i];
        }
        int d = 0;
        for (int c = 0; c < 3; c++) d += abs(ic->rgb[c][i] - m[0][c]);
        if (d > far) {
            far = d;
            for (int c = 0; c < 3; c++) m[1][c] = ic->rgb[c][i];
        }
    }
}

// Scale the drawn part of ic to fit a box of bw x bh, centred in the w x h area at out (bilinear).
static void place(const Icon *ic, const uint8_t *plane, uint8_t *out, int stride, int w, int h, float bw, float bh) {
    int x0 = 40, y0 = 40, x1 = 0, y1 = 0;
    for (int y = 0; y < 40; y++)
        for (int x = 0; x < 40; x++)
            if (ic->a[y * 40 + x] > 32) {
                if (x < x0) x0 = x;
                if (x >= x1) x1 = x + 1;
                if (y < y0) y0 = y;
                if (y >= y1) y1 = y + 1;
            }
    if (x1 <= x0 || y1 <= y0) return;
    float s = bw / (x1 - x0), sy = bh / (y1 - y0);
    if (sy < s) s = sy;
    float cx = (x0 + x1) / 2.0f, cy = (y0 + y1) / 2.0f;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            float u = (x + 0.5f - w / 2.0f) / s + cx - 0.5f, v = (y + 0.5f - h / 2.0f) / s + cy - 0.5f;
            int iu = (int)(u + 40) - 40, iv = (int)(v + 40) - 40;
            float fu = u - iu, fv = v - iv, sum = 0;
            for (int k = 0; k < 4; k++) {
                int px = iu + (k & 1), py = iv + (k >> 1);
                if (px < 0 || py < 0 || px >= 40 || py >= 40) continue;
                sum += plane[py * 40 + px] * ((k & 1) ? fu : 1 - fu) * ((k >> 1) ? fv : 1 - fv);
            }
            out[y * stride + x] = (uint8_t)(sum + 0.5f);
        }
}

// Write mask a (t->w x t->h) into texture t as alpha; BC3 gets white colour. The size stays.
static bool write_alpha(uint8_t *bntx, const Tex *t, const uint8_t *a) {
    static const uint8_t white[8] = {0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0};
    int fmt = t->fmt >> 8;
    if (fmt != FMT_BC3 && fmt != FMT_BC4) return false;
    uint32_t bpe = fmt == FMT_BC3 ? 16 : 8, wb = (t->w + 3) / 4, hb = (t->h + 3) / 4, bh = t->bh;
    while (bh > 1 && (bh / 2) * 8 >= hb) bh /= 2;          // the console lowers it for small textures
    uint32_t gw = (wb * bpe + 63) / 64;
    for (uint32_t y = 0; y < hb; y++)
        for (uint32_t x = 0; x < wb; x++)
            if (gob_addr(x * bpe, y, gw, bh) + bpe > t->size) return false;
    for (uint32_t y = 0; y < hb; y++)
        for (uint32_t x = 0; x < wb; x++) {
            uint8_t px[16], *dst = bntx + t->data + gob_addr(x * bpe, y, gw, bh);
            for (int p = 0; p < 16; p++) {
                uint32_t ix = x * 4 + p % 4, iy = y * 4 + p / 4;
                px[p] = ix < t->w && iy < t->h ? a[iy * t->w + ix] : 0;
            }
            bc4_encode(px, dst);
            if (fmt == FMT_BC3) memcpy(dst + 8, white, 8);
        }
    return true;
}

static bool draw_shop(uint8_t *bntx, size_t n, const Icon *ic) {
    Tex t;
    if (!tex_find(bntx, n, "RdtIcoShop^s", &t) || t.w > 256 || t.h > 256) return false;
    uint8_t *a = calloc(t.w, t.h);
    if (!a) return false;
    bool ok = true;
    if (t.w == 128 && t.h == 256)                          // 2on1: six animation frames of 64x56
        for (int i = 0; i < 6; i++) place(ic, ic->a, a + i / 2 * 64 * 128 + i % 2 * 64, 128, 64, 56, 44, 44);
    else if (t.w == 64 && t.h == 56) place(ic, ic->a, a, 64, 64, 56, 44, 44);
    else if (t.w == 20 && t.h == 40)                       // stock: the left half, mirrored by the layout
        for (int y = 0; y < 40; y++) memcpy(a + y * 20, ic->a + y * 40, 20);
    else ok = false;
    ok = ok && write_alpha(bntx, &t, a);
    free(a);
    return ok;
}

// ---- Rewards star ----

static void read_star(const uint8_t *src, Icon *ic) {
    uint8_t lin[5 * 8 * 8], half[20 * 32];
    deswizzle(src, STAR_SIZE, lin, 5, 8, 8, 1);
    bc4_decode_image(lin, 20, 32, half);
    memset(ic, 0, sizeof *ic);
    for (int y = 0; y < 32; y++)
        for (int x = 0; x < 20; x++) ic->a[y * 40 + x] = ic->a[y * 40 + 39 - x] = half[y * 20 + x];
}

static bool draw_star(uint8_t *bntx, size_t n, const Icon *ic) {
    Tex t;
    if (!tex_find(bntx, n, "RdtIcoHomeSplayFrame^s", &t) || t.w > 256 || t.h > 512) return false;
    uint8_t *a = calloc(t.w, t.h);
    if (!a) return false;
    bool ok = true;
    if (t.w == 256 && t.h == 512)                          // 2on1: 23 animation frames of 64x64
        for (int i = 0; i < 23; i++) place(ic, ic->a, a + i / 4 * 64 * 256 + i % 4 * 64, 256, 64, 64, 44, 44);
    else if (t.w == 20 && t.h == 32)                       // stock: the left half, mirrored by the layout
        for (int y = 0; y < 32; y++) memcpy(a + y * 20, ic->a + y * 40, 20);
    else ok = false;
    ok = ok && write_alpha(bntx, &t, a);
    free(a);
    return ok;
}

// ---- layouts ----
// 2on1 tints the buttons through the system palette (usd1 C_W ...) and vertex colours. For the two
// OpenPak buttons the palette is unbound and the colour set directly.

static bool section(const uint8_t *d, size_t n, size_t pos, uint32_t *size) {
    if (pos + 8 > n) return false;
    *size = rd32le(d + pos + 4);
    return *size >= 8 && *size <= n - pos;
}

static void unbind(uint8_t *usd, uint32_t size) {
    if (size < 12) return;
    uint32_t count = rd16le(usd + 8);
    for (uint32_t i = 0; i < count && 12 + 12 * (i + 1) <= size; i++) {
        uint32_t e = 12 + 12 * i, o = e + rd32le(usd + e);
        if (o >= size || !memchr(usd + o, 0, size - o)) continue;
        const char *k = (const char *)usd + o;
        if (!strcmp(k, "C_W") || !strcmp(k, "C_B") || !strcmp(k, "C_Id") || !strcmp(k, "C_TI")) usd[o] = 'X';
    }
}

// The pic1 pane called name, or NULL.
static uint8_t *find_pic(uint8_t *d, size_t n, const char *name, uint32_t *size) {
    if (n < 0x14 || memcmp(d, "FLYT", 4)) return NULL;
    for (size_t pos = rd16le(d + 6); section(d, n, pos, size); pos += *size)
        if (!memcmp(d + pos, "pic1", 4) && *size >= 8 + 96 && !strncmp((char *)d + pos + 12, name, 24)) return d + pos;
    return NULL;
}

// Colour pane name: vertex colours, its material's black and white colour, no palette. Alphas stay.
static void paint(uint8_t *d, size_t n, const char *name, const uint8_t *vtx, const uint8_t *black,
                  const uint8_t *white) {
    uint32_t size, msize;
    uint8_t *p = find_pic(d, n, name, &size);
    if (!p) return;
    for (int v = 0; v < 4; v++) memcpy(p + 8 + 76 + 4 * v, vtx, 3);
    uint32_t mi = rd16le(p + 8 + 92);
    for (size_t pos = rd16le(d + 6); section(d, n, pos, &msize); pos += msize) {
        uint8_t *m = d + pos;
        if (memcmp(m, "mat1", 4) || msize < 12 || mi >= rd16le(m + 8) || 12 + 4 * (mi + 1) > msize) continue;
        uint32_t o = rd32le(m + 12 + 4 * mi);
        if (o > msize || msize - o < 44) continue;
        memcpy(m + o + 36, black, 3);
        memcpy(m + o + 40, white, 3);
    }
    size_t next = (size_t)(p - d) + size;
    uint32_t usize;
    if (section(d, n, next, &usize) && !memcmp(d + next, "usd1", 4)) unbind(d + next, usize);
}

// Give the button pane name the palette colour of the eShop and Rewards buttons (31) instead of the
// Online button's own (32), as OpenPak does for its Chat icon. Anything else stays.
static void theme_base(uint8_t *d, size_t n, const char *name) {
    uint32_t size, usize;
    uint8_t *p = find_pic(d, n, name, &size);
    if (!p) return;
    size_t next = (size_t)(p - d) + size;
    if (!section(d, n, next, &usize) || memcmp(d + next, "usd1", 4) || usize < 12) return;
    uint8_t *usd = d + next;
    uint32_t count = rd16le(usd + 8);
    for (uint32_t i = 0; i < count && 12 + 12 * (i + 1) <= usize; i++) {
        uint32_t e = 12 + 12 * i, k = rd32le(usd + e), v = rd32le(usd + e + 4);
        if (k >= usize - e || v > usize - e || usize - e - v < 16 || v < 12) continue;
        if (!memchr(usd + e + k, 0, usize - e - k) || strcmp((char *)usd + e + k, "C_W")) continue;
        if (rd32le(usd + e + 8) == 0x00010004u && rd32le(usd + e + v) == 32) wr32le(usd + e + v, 31);
    }
}

// The file name in the archive, changed in place.
static uint8_t *member(const Sarc *s, uint8_t *raw, const char *name, size_t *n) {
    int k = sarc_find(s, name);
    if (k < 0) return NULL;
    *n = s->e[k].end - s->e[k].start;
    return raw + s->e[k].start;
}

// Switch a picture pane off; size 0 too, in case an animation turns it on again.
static void hide(uint8_t *d, size_t n, const char *name) {
    uint32_t size;
    uint8_t *p = find_pic(d, n, name, &size);
    if (!p) return;
    p[8] &= (uint8_t)~1u;
    memset(p + 8 + 68, 0, 8);
}

// ---- Community ----

// The mark in full colour. A BC3 texture keeps its format: colours plus the mask as alpha. A stock
// BC4 40x40 texture becomes BC1 (same size), which is OpenPak's own picture, ground included; that
// only fits a pane small enough to stay inside the circle (small_pane).
// Returns HUB_COLOUR, HUB_MASK (a one-colour texture that cannot take the colours) or 0.
enum { HUB_MASK = 1, HUB_COLOUR = 2 };
static int draw_hub(uint8_t *bntx, size_t n, const uint8_t *src, const uint8_t *bg, const uint8_t fx[3],
                    bool small_pane) {
    Tex t;
    if (!tex_find(bntx, n, "RdtIcoLR_00^s", &t) || t.w < 16 || t.h < 16 || t.w > 256 || t.h > 256) return 0;
    if ((t.fmt >> 8) == FMT_BC4) {
        if (t.w != 40 || t.h != 40 || t.size < HUB_SIZE || !small_pane) {
            Icon mono;
            read_hub(src, bg, &mono);
            uint8_t *m = calloc(t.w, t.h);
            if (!m) return 0;
            place(&mono, mono.a, m, t.w, t.w, t.h, t.w * 0.75f, t.h * 0.75f);
            bool drawn = write_alpha(bntx, &t, m);
            free(m);
            return drawn ? HUB_MASK : 0;
        }
        memcpy(bntx + t.data, src, HUB_SIZE);
        wr32le(bntx + t.brti + 0x1c, 0x1a01);
        wr32le(bntx + t.brti + 0x34, t.layout & ~7u);
        wr32le(bntx + t.brti + 0x58, 0x05040302);
        return HUB_COLOUR;
    }
    if ((t.fmt >> 8) != FMT_BC3) return 0;
    Icon ic;
    read_hub(src, bg, &ic);
    static const uint8_t NONE[3] = {0, 0, 0};
    const uint8_t *ground = bg ? bg : NONE;
    uint8_t marks[2][3];
    if (bg) { memcpy(marks[0], WHITE, 3); memcpy(marks[1], fx, 3); }
    else hub_marks(&ic, marks);
    uint8_t *a = calloc(4, (size_t)t.w * t.h);             // mask, red, green, blue
    if (!a) return 0;
    size_t px = (size_t)t.w * t.h;
    float box = t.w >= 128 ? 84 : t.w * 0.75f;             // 2on1 draws this mark 84 wide in 128x112
    for (int c = 0; c < 4; c++)
        place(&ic, c ? ic.rgb[c - 1] : ic.a, a + c * px, t.w, t.w, t.h, box, t.h * 0.75f);
    bool ok = write_alpha(bntx, &t, a);
    uint32_t wb = (t.w + 3) / 4, hb = (t.h + 3) / 4, bh = t.bh;
    while (bh > 1 && (bh / 2) * 8 >= hb) bh /= 2;
    for (uint32_t y = 0; ok && y < hb; y++)
        for (uint32_t x = 0; x < wb; x++) {
            uint8_t rgb[16][3];
            for (int p = 0; p < 16; p++) {
                uint32_t ix = x * 4 + p % 4, iy = y * 4 + p / 4;
                bool in = ix < t.w && iy < t.h && a[iy * t.w + ix];
                // edge pixels are blended with the ground: compare against both marks blended with it
                const uint8_t *mark = marks[1];
                if (in) {
                    size_t idx = (size_t)iy * t.w + ix;
                    int af = a[idx], ib = 255 - af, dw = 0, df = 0;
                    for (int c = 0; c < 3; c++) {
                        int v = a[(c + 1) * px + idx];
                        int ew = (af * marks[0][c] + ib * ground[c]) / 255 - v;
                        int ef = (af * marks[1][c] + ib * ground[c]) / 255 - v;
                        dw += ew * ew;
                        df += ef * ef;
                    }
                    if (dw < df) mark = marks[0];
                }
                memcpy(rgb[p], mark, 3);
            }
            bc1_encode((const uint8_t (*)[3])rgb, bntx + t.data + gob_addr(x * 16, y, (wb * 16 + 63) / 64, bh) + 8);
        }
    if (ok) wr32le(bntx + t.brti + 0x58, 0x05040302);
    free(a);
    return ok ? HUB_COLOUR : 0;
}

bool openpak_set_to_stock(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) return false;
    char line[128], key[32], value[32];
    bool stock = false;
    while (fgets(line, sizeof line, f))
        if (sscanf(line, " %31[^= \t] = %31s", key, value) == 2 && !strcasecmp(key, "home_theme"))
            stock = !strcasecmp(value, "stock") || !strcmp(value, "3");
    fclose(f);
    return stock;
}

static bool brand_ok(const uint8_t *brand, size_t n) {
    return brand && n >= MIN_BRAND_SIZE && n <= MAX_BRAND_SIZE && !memcmp(brand, "OPQB", 4) && rd32le(brand + 4) >= 3 &&
           crc32(0, brand + 16, n - 16) == rd32le(brand + 12);
}

static bool there(const char *root, const char *fmt, const char *tid) {
    char rel[128], path[512];
    struct stat st;
    snprintf(rel, sizeof rel, fmt, tid);
    return snprintf(path, sizeof path, "%s/%s", root, rel) < (int)sizeof path && !stat(path, &st);
}

const char *openpak_icon_clash(const char *root, const char **tid) {
    static const char *const MODULES[][2] = {{"00FF69636F6EFF00", "sys-icon"},
                                             {"00FF747765616BFF", "sys-tweak / sys-ticon"}};
    char path[512];
    uint8_t head[12] = {0};                                // magic, version, flags
    bool live = there(root, "%s", OPENPAK_SETTINGS);       // new in 0.8.0
    snprintf(path, sizeof path, "%s/" OPENPAK_BRAND, root);
    FILE *f = live ? NULL : fopen(path, "rb");
    if (f) {
        live = fread(head, 1, sizeof head, f) == sizeof head && !memcmp(head, "OPQB", 4) && (rd32le(head + 8) & THEME_CHAT);
        fclose(f);
    }
    for (int i = 0; live && i < 2; i++)
        if (there(root, "atmosphere/contents/%s/exefs.nsp", MODULES[i][0]) &&
            there(root, "atmosphere/contents/%s/flags/boot2.flag", MODULES[i][0])) {
            *tid = MODULES[i][0];
            return MODULES[i][1];
        }
    return NULL;
}

bool openpak_button_icons(const uint8_t *brand, size_t n, ButtonIcon out[BTN_COUNT]) {
    memset(out, 0, BTN_COUNT * sizeof *out);
    if (!brand_ok(brand, n)) return false;
    uint32_t flags = rd32le(brand + 8);
    bool colors = (flags & HAS_COLORS) && n >= COLORS_END;
    const uint8_t *bg = colors ? brand + BG_OFF : DEF_BG, *fx = colors ? brand + FX_OFF : DEF_FX;
    Icon ic;
    if (flags & HAS_HUB) {
        ButtonIcon *b = &out[BTN_ONLINE];
        bool own = !(flags & THEME_CHAT);                  // a button colour of its own
        read_hub(brand + HUB_OFF, own ? bg : NULL, &ic);
        memcpy(b->a, ic.a, sizeof b->a);
        memcpy(b->rgb, ic.rgb, sizeof b->rgb);
        memcpy(b->disc, bg, 3);
        b->ok = b->colour = true;
        b->has_disc = own;
    }
    if (flags & HAS_SHOP) {
        ButtonIcon *b = &out[BTN_SHOP];
        read_shop(brand + SHOP_OFF, &ic);
        memcpy(b->a, ic.a, sizeof b->a);
        memcpy(b->tint, fx, 3);
        b->ok = true;
    }
    if ((flags & HAS_STAR) && n >= STAR_END) {
        ButtonIcon *b = &out[BTN_SHARE];
        read_star(brand + STAR_OFF, &ic);
        for (int y = 0; y < 32; y++) memcpy(b->a + (y + 4) * 40, ic.a + y * 40, 40);     // 32 rows, centred
        memcpy(b->tint, brand + STAR_FG_OFF, 3);
        b->ok = true;
    }
    return true;
}

// A BC4 texture of at most 40 x 40 as a plane of its own size.
static bool read_bc4(const uint8_t *bntx, size_t n, const char *name, uint32_t w, uint32_t h, uint8_t *out) {
    Tex t;
    if (!tex_find(bntx, n, name, &t) || (t.fmt >> 8) != FMT_BC4 || t.w != w || t.h != h ||
        t.data > n || t.size > n - t.data) return false;
    uint32_t wb = w / 4, hb = h / 4, bh = t.bh;
    while (bh > 1 && (bh / 2) * 8 >= hb) bh /= 2;
    uint8_t lin[10 * 10 * 8];
    deswizzle(bntx + t.data, t.size, lin, wb, hb, 8, bh);
    bc4_decode_image(lin, w, h, out);
    return true;
}

bool stock_button_icons(const uint8_t *szs, size_t szs_n, ButtonIcon out[BTN_COUNT]) {
    static const uint8_t RED[3] = {0xe6, 0x00, 0x12}, BAG[3] = {0xe8, 0x50, 0x38}, SHARE[3] = {0x22, 0xb0, 0xb0};
    memset(out, 0, BTN_COUNT * sizeof *out);
    if (szs_n < 16 || memcmp(szs, "Yaz0", 4)) return false;
    Buf raw = {0};
    Sarc s = {0};
    bool ok = yaz0_decompress(szs, szs_n, &raw) && sarc_open(&s, raw.p, raw.n);
    int k = ok ? sarc_find(&s, "timg/__Combined.bntx") : -1;
    ok = k >= 0;
    if (ok) {
        const uint8_t *bntx = raw.p + s.e[k].start;
        size_t n = s.e[k].end - s.e[k].start;
        uint8_t half[20 * 40];
        ButtonIcon *b = &out[BTN_ONLINE];
        if ((b->ok = read_bc4(bntx, n, "RdtIcoLR_00^s", 40, 40, b->a))) {
            memset(b->tint, 0xff, 3);
            memcpy(b->disc, RED, 3);
            b->has_disc = true;
        }
        for (int i = BTN_SHOP; i <= BTN_SHARE; i++) {       // left halves, mirrored
            b = &out[i];
            int h = i == BTN_SHOP ? 40 : 32, top = (40 - h) / 2;
            if (!(b->ok = read_bc4(bntx, n, i == BTN_SHOP ? "RdtIcoShop^s" : "RdtIcoHomeSplayFrame^s", 20, h, half))) continue;
            for (int y = 0; y < h; y++)
                for (int x = 0; x < 20; x++) b->a[(y + top) * 40 + x] = b->a[(y + top) * 40 + 39 - x] = half[y * 20 + x];
            memcpy(b->tint, i == BTN_SHOP ? BAG : SHARE, 3);
        }
    }
    sarc_close(&s);
    buf_free(&raw);
    return ok;
}

bool openpak_brand_home(const uint8_t *brand, size_t brand_n, uint8_t **szs, size_t *szs_n) {
    if (!brand_ok(brand, brand_n)) return false;
    uint32_t flags = rd32le(brand + 8);
    const uint8_t *bg = (flags & HAS_COLORS) && brand_n >= COLORS_END ? brand + BG_OFF : DEF_BG;
    const uint8_t *fx = (flags & HAS_COLORS) && brand_n >= COLORS_END ? brand + FX_OFF : DEF_FX;
    if (*szs_n < 16 || memcmp(*szs, "Yaz0", 4)) return false;
    Buf raw = {0}, out = {0};
    Sarc s = {0};
    bool ok = yaz0_decompress(*szs, *szs_n, &raw) && sarc_open(&s, raw.p, raw.n);
    int k = ok ? sarc_find(&s, "timg/__Combined.bntx") : -1;
    ok = k >= 0;
    if (ok) {
        uint8_t *bntx = raw.p + s.e[k].start;              // changed in place: no size changes
        size_t n = s.e[k].end - s.e[k].start, sn = 0, hn = 0;
        uint8_t *shop = member(&s, raw.p, "blyt/RdtBtnShop.bflyt", &sn);
        uint8_t *hub = member(&s, raw.p, "blyt/RdtBtnLR.bflyt", &hn);
        bool any = false;
        if (flags & HAS_SHOP) {
            Icon ic;
            read_shop(brand + SHOP_OFF, &ic);
            if (draw_shop(bntx, n, &ic)) {
                any = true;
                static const char *panes[] = {"P_Pict", "P_ShopFill1", "P_ShopFill2", "P_ShopFill3",
                                              "P_ShopFill4", "P_ShopFill5", "P_Effect"};
                for (int i = 0; shop && i < 7; i++) paint(shop, sn, panes[i], fx, WHITE, WHITE);
            }
        }
        if (flags & HAS_HUB) {
            uint32_t size;
            uint8_t *p = hub ? find_pic(hub, hn, "P_LR_00", &size) : NULL;
            float w = 0, h = 0;
            if (p) { memcpy(&w, p + 8 + 68, 4); memcpy(&h, p + 8 + 72, 4); }
            bool theme = flags & THEME_CHAT;
            int drawn = draw_hub(bntx, n, brand + HUB_OFF, theme ? NULL : bg, fx, p && w <= 48 && h <= 48);
            if (drawn) {
                any = true;
                if (hub) {
                    if (drawn == HUB_COLOUR) paint(hub, hn, "P_LR_00", WHITE, BLACK, WHITE);   // texture colours
                    else paint(hub, hn, "P_LR_00", fx, WHITE, WHITE);
                    if (theme) theme_base(hub, hn, "P_PictBase");
                    else paint(hub, hn, "P_PictBase", WHITE, bg, bg);
                    paint(hub, hn, "P_Effect", fx, WHITE, WHITE);
                }
            }
        }
        if ((flags & HAS_STAR) && rd32le(brand + 4) >= 4 && brand_n >= STAR_END) {
            size_t pn = 0;
            uint8_t *splay = member(&s, raw.p, "blyt/RdtBtnSplay.bflyt", &pn);
            Icon ic;
            read_star(brand + STAR_OFF, &ic);
            if (draw_star(bntx, n, &ic)) {
                any = true;
                const uint8_t *gold = brand + STAR_FG_OFF;
                if (splay) {
                    paint(splay, pn, "P_Pict_00", gold, WHITE, WHITE);
                    paint(splay, pn, "P_Effect", gold, WHITE, WHITE);
                    hide(splay, pn, "P_Pict_01");          // the GameShare waves
                    hide(splay, pn, "P_Pict_02");
                    hide(splay, pn, "P_Pict_03");
                }
            }
        }
        ok = any && yaz0_compress(raw.p, raw.n, *szs, &out);
    }
    sarc_close(&s);
    buf_free(&raw);
    if (!ok) { buf_free(&out); return false; }
    free(*szs);
    *szs = out.p;
    *szs_n = out.n;
    return true;
}

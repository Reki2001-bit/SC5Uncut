// Turns a string into ARGB pixels. [K] = keyboard key in red, {A} {LB} = controller
// button icons, everything else white, all with a black stroke.
#include <vector>
#include <cstring>
#include <string>
#include "font.h"

static void glyphAt(std::vector<unsigned> &img, int w, int x0, int y0, char ch, int px, unsigned col) {
    const unsigned char *rows = glyph(ch);
    for (int y = 0; y < 7 * px; y++)
        for (int x = 0; x < 5 * px; x++)
            if (rows[y / px] & (16 >> (x / px))) img[(y0 + y) * w + x0 + x] = col;
}
// filled shape with rounded ends; r = corner radius
static void roundRect(std::vector<unsigned> &img, int w, int x0, int y0, int bw, int bh, int r, unsigned col) {
    for (int y = 0; y < bh; y++)
        for (int x = 0; x < bw; x++) {
            float fx = x + 0.5f, fy = y + 0.5f;
            float cx = fx < r ? (float)r : fx > bw - r ? (float)(bw - r) : fx;
            float cy = fy < r ? (float)r : fy > bh - r ? (float)(bh - r) : fy;
            if ((fx-cx)*(fx-cx) + (fy-cy)*(fy-cy) <= (float)r * r) img[(y0 + y) * w + x0 + x] = col;
        }
}
static bool g_monoButtons = false;       // black and white, like the game's own prompts

static bool isFace(const std::string &n) { return n == "A" || n == "B" || n == "X" || n == "Y"; }

static void raster(const char *t, int px, int &w, int &h, std::vector<unsigned> &out) {
    int n = (int)strlen(t), s = (px * 2 + 1) / 3; if (s < 1) s = 1;
    // first pass: width
    int total = 0;
    for (int i = 0; i < n; i++) {
        const char *end = t[i] == '{' ? strchr(t + i, '}') : NULL;
        if (end) {
            std::string name(t + i + 1, end);
            total += (isFace(name) ? 11 : (int)name.size() * 6 + 5) * px + px;
            i = (int)(end - t);
        } else total += 6 * px;
    }
    w = total - px + 2 * s; h = 11 * px + 2 * s;       // icons are 11 units tall, text 7
    std::vector<unsigned> fill(w > 0 && h > 0 ? w * h : 0, 0);
    int x = s; bool key = false;
    for (int i = 0; i < n; i++) {
        const char *end = t[i] == '{' ? strchr(t + i, '}') : NULL;
        if (end) {
            std::string name(t + i + 1, end);
            if (isFace(name)) {
                unsigned col = name == "A" ? 0xFF6CC24A : name == "B" ? 0xFFE0453A
                             : name == "X" ? 0xFF3F8FE0 : 0xFFF2C230;
                if (g_monoButtons) {                  // light ring, dim fill, light letter
                    int t2 = px / 2 > 0 ? px / 2 : 1;
                    roundRect(fill, w, x, s, 11 * px, 11 * px, 11 * px / 2, 0xFFC4C4C4);
                    roundRect(fill, w, x + t2, s + t2, 11 * px - 2 * t2, 11 * px - 2 * t2, (11 * px - 2 * t2) / 2, 0xFF5C5C5C);
                    col = 0xFFEDEDED;
                } else
                    roundRect(fill, w, x, s, 11 * px, 11 * px, 11 * px / 2, 0xFF2A2A2A);
                glyphAt(fill, w, x + 3 * px, s + 2 * px, name[0], px, col);
                x += 12 * px;
            } else {
                int bw = ((int)name.size() * 6 + 5) * px;
                unsigned ink = 0xFF181818;
                if (g_monoButtons) {
                    int t2 = px / 2 > 0 ? px / 2 : 1;
                    roundRect(fill, w, x, s + px, bw, 9 * px, 3 * px, 0xFFC4C4C4);
                    roundRect(fill, w, x + t2, s + px + t2, bw - 2 * t2, 9 * px - 2 * t2, 3 * px - t2, 0xFF5C5C5C);
                    ink = 0xFFEDEDED;
                } else
                    roundRect(fill, w, x, s + px, bw, 9 * px, 3 * px, 0xFFC8C8C8);
                for (size_t k = 0; k < name.size(); k++)
                    glyphAt(fill, w, x + (3 + 6 * (int)k) * px, s + 2 * px, name[k], px, ink);
                x += bw + px;
            }
            i = (int)(end - t);
            continue;
        }
        if (t[i] == '[') key = true;
        glyphAt(fill, w, x, s + 2 * px, t[i], px, key ? 0xFFD81E1E : 0xFFE8E8E8);
        if (t[i] == ']') key = false;
        x += 6 * px;
    }
    out = fill;
    for (int y = 0; y < h; y++)
        for (int xx = 0; xx < w; xx++) {
            if (!fill[y * w + xx]) continue;
            for (int dy = -s; dy <= s; dy++)
                for (int dx = -s; dx <= s; dx++) {
                    int X = xx + dx, Y = y + dy;
                    if (X >= 0 && Y >= 0 && X < w && Y < h && !out[Y * w + X]) out[Y * w + X] = 0xFF000000;
                }
        }
}

// several lines separated by '\n', left-aligned in one block
static void rasterBlock(const char *t, int px, int &w, int &h, std::vector<unsigned> &out) {
    std::vector<std::vector<unsigned> > lines;
    std::vector<int> lw, lh;
    std::string all(t);
    size_t from = 0;
    w = 0; h = 0;
    while (true) {
        size_t to = all.find('\n', from);
        std::string one = all.substr(from, to == std::string::npos ? std::string::npos : to - from);
        int a, b;
        std::vector<unsigned> p;
        raster(one.c_str(), px, a, b, p);
        lines.push_back(p); lw.push_back(a); lh.push_back(b);
        if (a > w) w = a;
        h += b;
        if (to == std::string::npos) break;
        from = to + 1;
    }
    out.assign(w > 0 && h > 0 ? w * h : 0, 0);
    int y = 0;
    for (size_t i = 0; i < lines.size(); i++) {
        if (!lines[i].empty())
            for (int r = 0; r < lh[i]; r++)
                memcpy(&out[(y + r) * w], &lines[i][r * lw[i]], lw[i] * 4);
        y += lh[i];
    }
    if (lines.size() < 2) return;
    int pad = 6 * px, W = w + 2 * pad, H = h + 2 * pad;     // dim panel behind a list
    std::vector<unsigned> panel(W * H, 0xB0000000);
    for (int r = 0; r < h; r++)
        for (int c = 0; c < w; c++)
            if (out[r * w + c]) panel[(r + pad) * W + c + pad] = out[r * w + c];
    out.swap(panel); w = W; h = H;
}

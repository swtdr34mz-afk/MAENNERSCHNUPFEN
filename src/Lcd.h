/* SPDX-License-Identifier: MPL-2.0
 * The display: 238 x 88 dots, its own letters (PixelFont.h), and its picture at the window's size, every dot with a hair of space round it. */
#pragma once
#include <array>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PixelFont.h"
#include "SwtdPicture.h"

class Lcd
{
public:
    static constexpr int W = 238, H = 88;
    std::array<uint8_t, W * H> dot{};
    bool operator==(const Lcd &o) const { return dot == o.dot; }
    void set(int x, int y, bool on = true) { if (x >= 0 && y >= 0 && x < W && y < H) dot[(size_t)(y * W + x)] = on; }
    void flip(int x, int y, int w, int h) { for (int j = y; j < y + h; ++j) for (int i = x; i < x + w; ++i) if (i >= 0 && j >= 0 && i < W && j < H) dot[(size_t)(j * W + i)] ^= 1; }
    void fill(int x, int y, int w, int h) { for (int j = y; j < y + h; ++j) for (int i = x; i < x + w; ++i) set(i, j); }
    void box(int x, int y, int w, int h) { fill(x, y, w, 1); fill(x, y + h - 1, w, 1); fill(x, y, 1, h); fill(x + w - 1, y, 1, h); }
    void line(int x0, int y0, int x1, int y1) { const int dx = std::abs(x1 - x0), dy = -std::abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1; int e = dx + dy; for (;;) { set(x0, y0); if (x0 == x1 && y0 == y1) break; const int d = 2 * e; if (d >= dy) { e += dy; x0 += sx; } if (d <= dx) { e += dx; y0 += sy; } } }
    static const Glyph &glyph(juce::juce_wchar c) { if (c >= 32 && c < 127) return GLYPHS[c - 32]; static const juce::juce_wchar U[] = {0xC4, 0xD6, 0xDC, 0xDF, 0xE4, 0xF6, 0xFC}; for (int i = 0; i < 7; ++i) if (U[i] == c) return GLYPHS[95 + i]; return GLYPHS['?' - 32]; }
    static int width(const juce::String &s, int z = 1) { int w = 0; for (auto p = s.getCharPointer(); !p.isEmpty();) w += glyph(p.getAndAdvance()).adv; return juce::jmax(0, w - 1) * z; }
    /* y: the top of the capitals; just: -1 from x, 0 round x, 1 up to x; room: shortened with .. if longer */
    void text(int x, int y, juce::String s, int just = -1, int room = 0, int z = 1)
    {
        if (room > 0 && width(s, z) > room) { while (s.isNotEmpty() && width(s + "..", z) > room) s = s.dropLastCharacters(1).trimEnd(); s << ".."; }
        const int w = width(s, z); if (just == 0) x -= w / 2; else if (just > 0) x -= w;
        for (auto p = s.getCharPointer(); !p.isEmpty();) { const auto &g = glyph(p.getAndAdvance()); for (int r = 0; r < 16; ++r) for (int c = 0; c < 15; ++c) if (g.row[r] >> c & 1) fill(x + c * z, y + (r - 2) * z, z, z); x += g.adv * z; }
    }
    /* its ink at w x h real dots */
    juce::Image picture(int w, int h, juce::Colour ink) const
    {
        auto im = swtd::picture(juce::Image::ARGB, juce::jmax(1, w), juce::jmax(1, h), true); juce::Image::BitmapData D(im, juce::Image::BitmapData::writeOnly);
        struct T { int c; float k; }; auto cover = [](int n, int cells, float shift, float gap) { std::vector<std::vector<T>> v((size_t)n); const float s = (float)cells / (float)n;
            for (int i = 0; i < n; ++i) { const float a = (float)i * s - shift, b = a + s; for (int c = juce::jmax(0, (int)std::floor(a)); c < cells && (float)c < b; ++c) { const float o = juce::jmin(b, (float)c + 1 - gap) - juce::jmax(a, (float)c + gap); if (o > 0) v[(size_t)i].push_back({c, o / s}); } } return v; };
        const auto X = cover(w, W, 0, .045f), Y = cover(h, H, 0, .045f), X2 = cover(w, W, .7f, 0), Y2 = cover(h, H, .7f, 0);
        for (int y = 0; y < h; ++y) { auto *o = reinterpret_cast<juce::PixelARGB *>(D.getLinePointer(y));
            for (int x = 0; x < w; ++x) { float a = 0, b = 0; for (auto &j : Y[(size_t)y]) for (auto &i : X[(size_t)x]) if (dot[(size_t)(j.c * W + i.c)]) a += i.k * j.k; for (auto &j : Y2[(size_t)y]) for (auto &i : X2[(size_t)x]) if (dot[(size_t)(j.c * W + i.c)]) b += i.k * j.k;
                const float al = 1 - (1 - .93f * juce::jmin(1.0f, a)) * (1 - .15f * b); o[x] = ink.withAlpha(al).getPixelARGB(); } }
        return im;
    }
};

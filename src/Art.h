/* SPDX-License-Identifier: MPL-2.0
 * The panel's pictures (res/, made by tools/preview and tools/parts), its letters, and a resampler that keeps the print sharp at any window size. */
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "BinaryData.h"
#include "SwtdPicture.h"
#include "Layout.h"

namespace art
{
/* a part of a picture at another size: Lanczos, its width following the reduction (no shimmer, no blur) */
inline juce::Image resample(const juce::Image &src, juce::Rectangle<float> r, int w, int h)
{
    w = juce::jmax(1, w); h = juce::jmax(1, h);
    auto dst = swtd::picture(src.getFormat(), w, h, true);
    struct Tap { int from; std::vector<float> k; };
    auto taps = [](float at, float len, int n, int size) {
        std::vector<Tap> t((size_t)n); const float s = len / (float)n, rad = 2.0f * juce::jmax(1.0f, s);
        for (int i = 0; i < n; ++i) {
            const float c = at + ((float)i + .5f) * s - .5f; const int a = juce::jlimit(0, size - 1, (int)std::ceil(c - rad)), b = juce::jlimit(0, size - 1, (int)std::floor(c + rad)); float sum = 0;
            for (int j = a; j <= b; ++j) { const float x = ((float)j - c) / rad * 2.0f, p = juce::MathConstants<float>::pi * x; const float k = std::fabs(x) < 1e-4f ? 1.0f : std::fabs(x) >= 2 ? 0.0f : 2 * std::sin(p) * std::sin(p * .5f) / (p * p); t[(size_t)i].k.push_back(k); sum += k; }
            for (auto &k : t[(size_t)i].k) k /= sum; t[(size_t)i].from = a; }
        return t; };
    const auto tx = taps(r.getX(), r.getWidth(), w, src.getWidth()), ty = taps(r.getY(), r.getHeight(), h, src.getHeight());
    const int y0 = ty.front().from, y1 = juce::jmin(src.getHeight() - 1, ty.back().from + (int)ty.back().k.size() - 1);
    const juce::Image::BitmapData S(src, juce::Image::BitmapData::readOnly); juce::Image::BitmapData D(dst, juce::Image::BitmapData::writeOnly);
    const int ch = juce::jmin(S.pixelStride, D.pixelStride), sp = S.pixelStride, dp = D.pixelStride; const bool alpha = src.hasAlphaChannel();
    std::vector<float> mid((size_t)((y1 - y0 + 1) * w * ch));
    for (int y = y0; y <= y1; ++y) { const auto *q = S.getLinePointer(y); float *m = &mid[(size_t)((y - y0) * w * ch)];
        for (int x = 0; x < w; ++x, m += ch) { const auto &t = tx[(size_t)x]; const auto *p = q + t.from * sp; for (float k : t.k) { for (int c = 0; c < ch; ++c) m[c] += k * (float)p[c]; p += sp; } } }
    std::vector<float> line((size_t)(w * ch));
    for (int y = 0; y < h; ++y) { std::fill(line.begin(), line.end(), 0.0f); const auto &t = ty[(size_t)y];
        for (size_t i = 0; i < t.k.size(); ++i) { const float k = t.k[i]; const float *m = &mid[(size_t)((t.from + (int)i - y0) * w * ch)]; for (size_t x = 0; x < line.size(); ++x) line[x] += k * m[x]; }
        auto *o = D.getLinePointer(y); for (int x = 0; x < w; ++x, o += dp) { for (int c = 0; c < ch; ++c) o[c] = (juce::uint8)juce::jlimit(0.0f, 255.0f, line[(size_t)(x * ch + c)] + .5f);
            if (alpha) { const auto a = juce::jmax(o[0], o[1], o[2], o[3]); reinterpret_cast<juce::PixelARGB *>(o)->setAlpha(juce::jmax(reinterpret_cast<juce::PixelARGB *>(o)->getAlpha(), a)); } } }
    return dst;
}

/* everything loaded once, freed with the last window */
struct Set
{
    juce::Image panel, half, casing, led, tag, turn, wear;                       /* (panel: two dots a unit; half: one) */
    juce::Typeface::Ptr print, title;
    Set()
    {
        auto load = [](const void *d, int n) { return swtd::soft(juce::ImageFileFormat::loadFrom(d, (size_t)n)); };
        panel = load(BinaryData::panel_jpg, BinaryData::panel_jpgSize); casing = load(BinaryData::case_jpg, BinaryData::case_jpgSize);
        led = load(BinaryData::led_png, BinaryData::led_pngSize).convertedToFormat(juce::Image::ARGB); tag = load(BinaryData::swtdr34mztag_png, BinaryData::swtdr34mztag_pngSize);
        turn = load(BinaryData::knob_turn_png, BinaryData::knob_turn_pngSize).convertedToFormat(juce::Image::ARGB); wear = load(BinaryData::wear_png, BinaryData::wear_pngSize).convertedToFormat(juce::Image::ARGB);
        half = swtd::picture(juce::Image::RGB, PANEL_W, PANEL_H, false);
        { const juce::Image::BitmapData S(panel, juce::Image::BitmapData::readOnly); juce::Image::BitmapData D(half, juce::Image::BitmapData::writeOnly);
          for (int y = 0; y < PANEL_H; ++y) { const auto *a = S.getLinePointer(y * 2), *b = S.getLinePointer(y * 2 + 1); auto *o = D.getLinePointer(y); for (int x = 0; x < PANEL_W; ++x, a += 2 * S.pixelStride, b += 2 * S.pixelStride, o += D.pixelStride) for (int c = 0; c < 3; ++c) o[c] = (juce::uint8)((a[c] + a[c + S.pixelStride] + b[c] + b[c + S.pixelStride] + 2) >> 2); } }
        print = juce::Typeface::createSystemTypefaceFor(BinaryData::Print_ttf, BinaryData::Print_ttfSize); title = juce::Typeface::createSystemTypefaceFor(BinaryData::Title_ttf, BinaryData::Title_ttfSize);
    }
    juce::Font font(float em) const { return juce::Font(juce::FontOptions(print).withPointHeight(em)); }
    juce::Font big(float em) const { return juce::Font(juce::FontOptions(title).withPointHeight(em)); }
};
const juce::Colour WHITE{0xffe4e7e7}, GREY{0xff98a0a2}, RED{0xffff4a48}, PLATE{0xff292d2e};

/* one line, squeezed a little if it has to be, never cut */
inline void line(juce::Graphics &g, const juce::Font &f, const juce::String &s, juce::Rectangle<float> r, juce::Justification j)
{
    juce::GlyphArrangement a; a.addLineOfText(f, s, 0, 0); const float w = a.getBoundingBox(0, -1, true).getWidth();
    const float k = w > r.getWidth() ? juce::jmax(.6f, r.getWidth() / w) : 1.0f, W = w * k;
    const float x = j.testFlags(juce::Justification::right) ? r.getRight() - W : j.testFlags(juce::Justification::horizontallyCentred) ? r.getCentreX() - W * .5f : r.getX();
    a.draw(g, juce::AffineTransform::scale(k, 1.0f).translated(x, r.getCentreY() + f.getHeightInPoints() * .35f));
}
} // namespace art

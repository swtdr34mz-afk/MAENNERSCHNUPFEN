/* SPDX-License-Identifier: MPL-2.0 */
#include "Panel.h"
#include "Osc.h"
using namespace mfs; using P_ = MfsProcessor; using juce::Graphics; using juce::Rectangle; using juce::Colour;
namespace {
constexpr float HX = 66, HY = 62;
struct Live { virtual ~Live() = default; virtual void poll() = 0; };
bool strokes(int p) { return INFO[p].kind == LIN; }

/* everything that turns a parameter: drag, wheel, double click, right click; one gesture for the host, one step for UNDO */
class Control : public juce::Component, public Live
{
public:
    explicit Control(MfsPanel &p) : panel(p) {}
    ~Control() override { if (held) swtd::gestureEnd(held); }       /* (the window closed with the knob in the hand) */
    virtual int target() const = 0;
    juce::RangedAudioParameter *param() const { const int t = target(); return t < 0 ? nullptr : panel.proc.param(t); }
    float reach = 420; bool across = false;
    void mouseDown(const juce::MouseEvent &e) override
    {
        moved = false; held = nullptr; auto *p = param(); if (!p) return;
        if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, p); return; }
        held = p; id = target(); start = p->getValue(); last = {}; panel.remember(INFO[id].id); swtd::gestureBegin(p); panel.touched(id);
    }
    void mouseDrag(const juce::MouseEvent &e) override
    {
        if (!held) return; const auto d = e.getOffsetFromDragStart().toFloat(), s = d - last; last = d;
        start += (across ? s.x - s.y * .5f : s.x * .5f - s.y) / reach * (e.mods.isShiftDown() ? .15f : 1.0f); if (d.getDistanceFromOrigin() > 3) moved = true;
        const float to = juce::jlimit(0.0f, 1.0f, start), v = INFO[id].kind == LIN ? to : held->convertTo0to1(std::round(held->convertFrom0to1(to))); start = to;      /* (past an end nothing is stored: the way back starts at once) */
        if (moved && std::fabs(v - held->getValue()) > 1e-6f) { held->setValueNotifyingHost(v); panel.touched(id); }
    }
    void mouseUp(const juce::MouseEvent &) override { if (held) { swtd::gestureEnd(std::exchange(held, nullptr)); panel.history.close(); if (!moved) clicked(); } }
    virtual void clicked() {}
    void mouseDoubleClick(const juce::MouseEvent &e) override { if (auto *p = param(); p && !e.mods.isPopupMenu() && doubleResets()) { panel.remember(INFO[target()].id); swtd::gestureBegin(p); p->setValueNotifyingHost(p->getDefaultValue()); swtd::gestureEnd(p); panel.touched(target()); } }
    virtual bool doubleResets() const { return true; }
    void mouseWheelMove(const juce::MouseEvent &e, const juce::MouseWheelDetails &w) override
    {
        auto *p = param(); if (!p) return; const int t = target(), s = swtd::wheelSteps(this, w); if (!s) return;
        const float step = INFO[t].kind == LIN ? (e.mods.isShiftDown() ? .002f : .016f) : 1.0f / juce::jmax(1.0f, INFO[t].hi - INFO[t].lo), v = juce::jlimit(0.0f, 1.0f, p->getValue() + step * (float)s);
        if (std::fabs(v - p->getValue()) < 1e-6f) return;
        panel.remember(INFO[t].id); swtd::gestureTouch(this, p); p->setValueNotifyingHost(v); panel.touched(t);
    }
    void poll() override { auto *p = param(); const float v = p ? p->getValue() : 0; const int t = target(); if (v != seen || t != seenT) { seen = v; seenT = t; repaint(); } }
    swtd::Found tip() const { swtd::Found f; if (const int t = target(); t >= 0) { f.param = panel.proc.param(t); f.label = INFO[t].name; } return f; }
protected:
    MfsPanel &panel; juce::RangedAudioParameter *held = nullptr; int id = 0, seenT = -2; float start = 0, seen = -1; juce::Point<float> last; bool moved = false;
};

class Knob : public Control
{
public:
    static constexpr int S = 124;
    Knob(MfsPanel &p, int k) : Control(p), index(k) { setBounds(Rectangle<int>(S, S).withCentre({(int)KNOBS[k].x, (int)KNOBS[k].y})); }
    int target() const override { return panel.knobParam(index); }
    bool hitTest(int x, int y) override { return std::hypot((float)x - S / 2, (float)y - S / 2) < 50; }
    /* the whole knob turns: its ribs (eight pictures from one rib to the next, 15 degrees), the scratches on its cap and the line; the light stays */
    void paint(Graphics &g) override
    {
        const float d = g.getInternalContext().getPhysicalPixelScaleFactor(), deg = -150 + 300 * juce::jmax(0.0f, seen), a = juce::degreesToRadians(deg), sx = std::sin(a), cy = -std::cos(a), C = S / 2; const bool dead = target() < 0;
        const int step = ((int)std::lround(deg / 15 * 8) + index * 3 + 800) % 8; g.setImageResamplingQuality(Graphics::highResamplingQuality); g.drawImage(panel.cap(step, d), getLocalBounds().toFloat());
        { const auto &w = panel.worn((index * 5 + index / 4) % 4, d); const float k = 72.0f / (float)w.getWidth(); g.setOpacity(.8f); g.drawImageTransformed(w, juce::AffineTransform::scale(k).translated(C - 36, C - 36).rotated(a + (float)index * 1.9f, C, C)); g.setOpacity(1); }
        struct L { float w, o; Colour c; }; for (auto &s : {L{10.5f, 1.2f, Colour(0x78000000)}, L{8.6f, 0, Colour(0xff969896)}, L{6.4f, -.5f, Colour(0xffd8d9d4)}})
            { juce::Path q; q.startNewSubPath(C + 4 * sx + s.o, C + 4 * cy + s.o); q.lineTo(C + 35 * sx + s.o, C + 35 * cy + s.o); g.setColour(dead ? s.c.withMultipliedAlpha(.35f) : s.c); g.strokePath(q, juce::PathStrokeType(s.w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
    }
private: int index;
};

class Button : public juce::Component, public Live
{
public:
    Button(MfsPanel &p, int b) : index(b), panel(p) { setBounds(Rectangle<int>(72, 72).withCentre({(int)BTNS[b].x, (int)BTNS[b].y})); setTitle(MfsPanel::buttonName(b)); }
    bool hitTest(int x, int y) override { return x >= 1 && x < 71 && y >= 1 && y < 71; }
    void paint(Graphics &g) override
    {
        const auto r = getLocalBounds().toFloat().reduced(2.5f);
        if (down) { g.setColour(juce::Colours::black.withAlpha(.34f)); g.fillRoundedRectangle(r, 4); g.setGradientFill({juce::Colours::black.withAlpha(.45f), 0, r.getY(), juce::Colours::transparentBlack, 0, r.getY() + 12, false}); g.fillRoundedRectangle(r, 4); }
        else if (over) { g.setColour(juce::Colours::white.withAlpha(.045f)); g.fillRoundedRectangle(r, 4); }
    }
    void mouseEnter(const juce::MouseEvent &) override { over = true; repaint(); }
    void mouseExit(const juce::MouseEvent &) override { over = false; repaint(); }
    void mouseDown(const juce::MouseEvent &e) override { if (e.mods.isPopupMenu()) { if (const int p = own(); p >= 0) swtd::MidiLearn::showMenuFor(*this, panel.proc.param(p)); return; } down = true; repaint(); panel.press(index, this); }
    void mouseUp(const juce::MouseEvent &) override { down = false; repaint(); }
    void poll() override {}
    int own() const { using M = MfsPanel; const int l = panel.proc.ui[P_::U_LFO], o = panel.proc.ui[P_::U_OSC]; switch (index) { case M::B_ARPON: return arp; case M::B_OSC3: return o3on; case M::B_MONO: return keymode; case M::B_SYNC: return oscsync; case M::B_HOLD: return hold; case M::B_F1: return mode1; case M::B_F2: return mode2; case M::B_OCTUP: case M::B_OCTDOWN: return octave;
        case M::B_LFOENV: return l == 0 ? l1env : l == 1 ? l2env : -1; case M::B_LFOSHAPE: return l == 0 ? l1shape : l == 1 ? l2shape : l3shape; case M::B_MODEL: return o == 0 ? o1model : o == 1 ? o2model : -1; default: return -1; } }
    swtd::Found tip() const { swtd::Found f; f.label = MfsPanel::buttonName(index); return f; }
    int index;
protected: MfsPanel &panel; bool down = false, over = false;
};

/* the same function as a printed key, for the SOUND view's head */
class Key : public Button
{
public:
    Key(MfsPanel &p, int b, Rectangle<int> r, juce::String t) : Button(p, b), text(std::move(t)) { setBounds(r); }
    bool hitTest(int, int) override { return true; }
    void paint(Graphics &g) override
    {
        const auto r = getLocalBounds().toFloat().reduced(2); const bool on = (index == MfsPanel::B_SOUND);
        g.setColour(on ? art::WHITE : art::PLATE.brighter(over ? .12f : 0).darker(down ? .3f : 0)); g.fillRoundedRectangle(r, 6); g.setColour(art::GREY); g.drawRoundedRectangle(r, 6, 2);
        g.setColour(on ? Colour(0xff262a2b) : art::WHITE); art::line(g, panel.pictures().font(18.5f), text, r.reduced(4, 0), juce::Justification::centred);
    }
private: juce::String text;
};

class Display : public juce::Component, public Live
{
public:
    Display(MfsPanel &p, Rectangle<int> r, bool strip_) : panel(p), strip(strip_) { setBounds(r); setMouseCursor(juce::MouseCursor::PointingHandCursor); setTitle("Display"); }
    void poll() override { Lcd l; if (strip) panel.drawStrip(l); else panel.draw(l); if (!(l == lcd) || im.isNull()) { lcd = l; im = {}; repaint(); } }
    void paint(Graphics &g) override
    {
        const auto r = getLocalBounds().toFloat(); const float d = g.getInternalContext().getPhysicalPixelScaleFactor();
        if (strip) { g.setColour(Colour(0xff0f1112)); g.fillRoundedRectangle(r, 7); g.setColour(Colour(0xffa3c4c5)); g.fillRoundedRectangle(r.reduced(5), 3); }
        const auto ink = strip ? r.reduced(10, 0).withHeight((r.getWidth() - 20) * (float)Lcd::H / (float)Lcd::W).withY(8) : r;
        if (im.isNull() || std::fabs(d - scale) > .01f) { scale = d; im = lcd.picture(juce::roundToInt(ink.getWidth() * d), juce::roundToInt(ink.getHeight() * d), Colour(0xff202c34)); }
        if (strip) g.reduceClipRegion(r.reduced(5).toNearestInt());
        g.setImageResamplingQuality(Graphics::highResamplingQuality); g.drawImage(im, ink);
    }
    void mouseUp(const juce::MouseEvent &e) override { if (e.mods.isPopupMenu()) { panel.browse(this); return; } if (strip || e.position.y < (float)getHeight() * .18f) panel.browse(this); else panel.press(MfsPanel::B_PAGER, this); }
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w) override { if (const int s = swtd::wheelSteps(this, w)) panel.press(s > 0 ? MfsPanel::B_UP : MfsPanel::B_DOWN); }
private: MfsPanel &panel; bool strip; Lcd lcd; juce::Image im; float scale = 0;
};

/* one line of the SOUND view: its name is printed with the background */
class Strip : public Control
{
public:
    Strip(MfsPanel &p, int i, Rectangle<int> r) : Control(p), prm(i) { setBounds(r); across = true; reach = INFO[i].kind == LIN ? (float)r.getWidth() : juce::jmax(160.0f, 14.0f * (INFO[i].hi - INFO[i].lo)); setMouseCursor(strokes(i) || !INFO[i].names ? juce::MouseCursor::NormalCursor : juce::MouseCursor::PointingHandCursor); }
    int target() const override { return prm; }
    bool doubleResets() const override { return INFO[prm].names == nullptr; }
    void clicked() override
    {
        if (!INFO[prm].names) return;
        if (INFO[prm].hi - INFO[prm].lo < 1.5f) { panel.proc.set(prm, panel.proc.value(prm) > .5f ? 0.0f : 1.0f); panel.touched(prm); return; }
        juce::PopupMenu m; const int now = juce::roundToInt(panel.proc.value(prm)); for (int k = (int)INFO[prm].lo; k <= (int)INFO[prm].hi; ++k) m.addItem(k + 1, INFO[prm].names[k], true, k == now);
        m.showMenuAsync(MfsPanel::inside(this), [s = juce::Component::SafePointer<Strip>(this)](int r) { if (s != nullptr && r > 0) { s->panel.remember(INFO[s->prm].id); s->panel.proc.set(s->prm, (float)(r - 1)); s->panel.touched(s->prm); } });
    }
    void paint(Graphics &g) override
    {
        const Info &I = INFO[prm]; const auto r = getLocalBounds().toFloat(); char t[40]; words(prm, panel.proc.value(prm), t, sizeof t); const float v = juce::jlimit(0.0f, 1.0f, seen);
        const bool sw = I.names && I.hi - I.lo < 1.5f && I.kind == SW; g.setColour(art::WHITE);
        if (sw) { const bool on = v > .5f; const juce::Point<float> c(r.getRight() - 14, 12.5f); if (on) { g.setGradientFill({art::RED.withAlpha(.75f), c, art::RED.withAlpha(0.0f), c.translated(12.5f, 0), true}); g.fillEllipse(Rectangle<float>(25, 25).withCentre(c)); } g.setColour(on ? Colour(0xffff7d74) : Colour(0xff4a1d1d)); g.fillEllipse(Rectangle<float>(12, 12).withCentre(c)); g.setColour(on ? Colour(0xffffe4dc) : Colour(0xff6d3533)); g.fillEllipse(Rectangle<float>(5, 5).withCentre(c.translated(-1, -1)));
            g.setColour(on ? art::WHITE : art::GREY); art::line(g, panel.pictures().font(18.5f), t, {r.getRight() - 90, 0, 58, 22}, juce::Justification::right); return; }
        art::line(g, panel.pictures().font(18.5f), t, {r.getWidth() * (I.names ? .42f : .60f), 0, r.getWidth() * (I.names ? .58f : .40f) - 1, 22}, juce::Justification::right);
        const Rectangle<float> b(0, 25, r.getWidth(), 3.2f); g.setColour(Colour(0xff0c0e0f)); g.fillRoundedRectangle(b, 1.6f); g.setColour(juce::Colours::white.withAlpha(.06f)); g.fillRect(b.withY(28.4f).withHeight(.8f));
        const float mid = I.lo < 0 ? -I.lo / (I.hi - I.lo) : 0, x0 = b.getWidth() * juce::jmin(mid, v), x1 = b.getWidth() * juce::jmax(mid, v); const float x = b.getWidth() * v;
        g.setColour(I.names ? art::GREY.withAlpha(.55f) : art::RED); if (!I.names && x1 - x0 > .5f) g.fillRoundedRectangle(x0, b.getY(), x1 - x0, b.getHeight(), 1.6f);
        g.setColour(I.names ? art::GREY : Colour(0xffffb4aa)); g.fillRoundedRectangle(juce::jlimit(0.0f, b.getWidth() - 5, x - 2.5f), b.getY() - 2.2f, 5, 7.6f, 1.5f);
    }
private: int prm;
};

/* the SOUND view's plan: columns, group frames and lines */
struct Spot { int p; const char *n; Rectangle<int> r; };
struct Frame { const char *t; Rectangle<int> r; };
struct Plan { std::vector<Spot> spots; std::vector<Frame> frames; };
const Plan &plan()
{
    static const Plan P = [] {
        Plan q; constexpr int X0 = 36, CW = 283, GAP = 15, TOP = 146, RH = 31, MW = 2560 - 2 * X0 - 7 * (CW + GAP); std::array<int, 8> y; y.fill(TOP);
        auto colX = [&](int c) { return X0 + (c < 6 ? c * (CW + GAP) : 6 * (CW + GAP) + (c == 7 ? MW + GAP : 0)); };      /* (the matrix sits between the sixth column and the effects) */
        for (auto &g : soundGroups()) { const int c = g.col == 6 ? 7 : g.col, x = colX(c), h = (int)g.rows.size() * RH + 20; q.frames.push_back({g.title, {x, y[(size_t)c], CW, h}}); int yy = y[(size_t)c] + 12; for (auto &r : g.rows) { q.spots.push_back({r.p, r.n, {x + 12, yy, CW - 24, RH}}); yy += RH; } y[(size_t)c] += h + 41; }
        const int x = colX(6); q.frames.push_back({"MATRIX", {x, TOP, MW, 24 * RH + 5 * 11 + 20}}); int yy = TOP + 12; const int half = (MW - 24) * 56 / 100;
        for (int s = 0; s < 6; ++s) { const int b = m1src + s * SLOT; static const char *const N[] = {"Slot 1", "Slot 2", "Slot 3", "Slot 4", "Slot 5", "Slot 6"}; q.spots.push_back({b, N[s], {x + 12, yy, MW - 24, RH}}); yy += RH;
            for (int t = 0; t < 3; ++t, yy += RH) { q.spots.push_back({b + 1 + t * 2, ">", {x + 12, yy, half - 8, RH}}); q.spots.push_back({b + 2 + t * 2, "", {x + 12 + half, yy, MW - 24 - half, RH}}); } yy += 11; }
        return q; }();
    return P;
}
struct Seg { const char *t; float x, y, w; std::array<float, 4> area; };
} // namespace

/* =================================================================================== the panel === */
MfsPanel::MfsPanel(MfsProcessor &p) : proc(p)
{
    setOpaque(true); setBounds(0, 0, W, H);
    auto put = [this](auto &list, auto c) { addChildComponent(*c); list.push_back(std::move(c)); };
    for (int i = 0; i < NKNOBS; ++i) put(front, std::make_unique<Knob>(*this, i));
    for (int i = 0; i < NBTNS; ++i) put(front, std::make_unique<Button>(*this, i));
    put(front, std::make_unique<Display>(*this, Rectangle<float>(LCD_X, LCD_Y, LCD_W, LCD_H).toNearestInt(), false));
    for (auto &s : plan().spots) put(sound, std::make_unique<Strip>(*this, s.p, s.r));
    struct K { int b; const char *t; int w; }; int x = 806; auto keys = [&](std::initializer_list<K> l) { for (auto &k : l) { put(sound, std::make_unique<Key>(*this, k.b, Rectangle<int>(x, 40, k.w, 44), k.t)); x += k.w + 6; } x += 16; };
    keys({{B_PANEL, "PANEL", 92}, {B_SOUND, "SOUND", 92}}); keys({{B_PREV, "<", 44}}); x -= 16; put(sound, std::make_unique<Display>(*this, Rectangle<int>(x, 40, 500, 44), true)); x += 506; keys({{B_NEXT, ">", 44}}); keys({{B_BROWSE, "BROWSE", 94}, {B_STORE, "STORE", 82}}); keys({{B_UNDO, "UNDO", 78}, {B_REDO, "REDO", 78}}); keys({{B_INIT, "INIT", 66}, {B_MUTATE, "MUTATE", 92}});
    for (int i = 0; i < NLEDS; ++i) shown[i] = ledLevel(i);
    showView(); timerCallback(); startTimerHz(30);
}
MfsPanel::~MfsPanel() { stopTimer(); dialog.reset(); }

void MfsPanel::showView() { const bool s = view() == 1; for (auto &c : front) c->setVisible(!s); for (auto &c : sound) c->setVisible(s); sharp.forget(); repaint(); if (viewChanged) viewChanged(); }

std::vector<szoom::Section> MfsPanel::sections() const
{
    std::vector<szoom::Section> v;
    if (view() == 1) { for (auto &f : plan().frames) { const auto r = f.r.toFloat(); v.push_back({r, {r.getX() + 12, r.getY() - 27, 200, 28}}); } return v; }
    for (auto &s : {Seg{"MATRIX", 258, 140, 120, {251, 114, 192, 406}}, Seg{"MODULATORS", 462, 140, 176, {441, 114, 514, 406}}, Seg{"OSCILLATORS", 980, 140, 172, {955, 114, 704, 406}}, Seg{"MIXER", 1682, 140, 106, {1655, 114, 172, 876}}, Seg{"FILTERS", 1848, 140, 120, {1823, 114, 665, 406}}, Seg{"ARP", 60, 347, 86, {54, 320, 196, 200}}, Seg{"EFFECTS", 60, 562, 126, {54, 535, 698, 455}}, Seg{"FILTER ENVELOPE", 1848, 562, 212, {1823, 535, 665, 217}}, Seg{"AMPLIFIER ENVELOPE", 1848, 794, 250, {1823, 767, 665, 223}}, Seg{"DISPLAY", 1056, 772, 300, {760, 540, 892, 450}}})
        v.push_back({{s.area[0], s.area[1], s.area[2], s.area[3]}, {s.x, s.y - 27, s.w, 27}});
    return v;
}

void MfsPanel::paintBackground(Graphics &g, float d, Rectangle<float> part)
{
    if (view() == 0) {                                              /* the photograph-like panel, at this size */
        const bool fine = d > 1.02f; auto &src = fine ? set->panel : set->half; const float k = fine ? 2.0f : 1.0f;
        g.drawImage(art::resample(src, part * k, juce::roundToInt(part.getWidth() * d), juce::roundToInt(part.getHeight() * d)), part); return; }
    g.drawImage(set->casing, getLocalBounds().toFloat());
    g.setColour(art::WHITE); art::line(g, set->big(60), juce::String::fromUTF8("MÄNNERSCHNUPFEN"), {HX, HY - 40, 720, 88}, juce::Justification::left);
    for (float x : {2404.0f, 2458.0f}) { g.setColour(art::GREY); g.drawEllipse(x - 17, 45, 34, 34, 2); }
    art::line(g, set->font(22), "?", {2441, 45, 34, 34}, juce::Justification::centred); g.fillRoundedRectangle(2396, 55, 12, 14, 3); { juce::Path q; q.addCentredArc(2409.5f, 61.5f, 4.5f, 4.5f, 0, 0, juce::MathConstants<float>::pi, true); g.strokePath(q, juce::PathStrokeType(2.4f)); }
    for (auto &f : plan().frames) {
        const auto r = f.r.toFloat(); const auto ft = set->font(18); juce::GlyphArrangement a; a.addLineOfText(ft, f.t, 0, 0); const float tw = a.getBoundingBox(0, -1, true).getWidth(), x = r.getX() + 12, x2 = x + tw + 44, y = r.getY();
        g.setColour(art::PLATE.withAlpha(.90f)); g.fillRoundedRectangle(r, 12); g.setColour(art::WHITE); g.drawRoundedRectangle(r, 12, 3);
        juce::Path q; q.startNewSubPath(x, y + 1); q.lineTo(x + 3, y - 18); q.lineTo(x + 10, y - 26); q.lineTo(x2 - 14, y - 26); q.lineTo(x2 - 6, y - 18); q.lineTo(x2, y + 1); q.closeSubPath(); g.fillPath(q); g.setColour(Colour(0xff262a2b)); art::line(g, ft, f.t, {x, y - 25, x2 - x, 25}, juce::Justification::centred); }
    { const float th = 44, tw = th * (float)set->tag.getWidth() / (float)set->tag.getHeight(); g.setOpacity(.85f); g.drawImage(art::resample(set->tag, set->tag.getBounds().toFloat(), juce::roundToInt(tw * d), juce::roundToInt(th * d)), {2524 - tw, 1002, tw, th}); }
    g.setColour(Colour(0xffc4cacb)); for (auto &s : plan().spots) if (*s.n) art::line(g, set->font(18.5f), s.n, {(float)s.r.getX(), (float)s.r.getY(), (float)s.r.getWidth() * (INFO[s.p].names && INFO[s.p].kind == INT ? .47f : .64f), 22}, juce::Justification::left);
}

void MfsPanel::paint(Graphics &g)
{
    const float d = g.getInternalContext().getPhysicalPixelScaleFactor(), full = sharp.fullCapped(d, (float)W, (float)H, 6.0f);
    if (backgroundView != view()) { backgroundView = view(); background = {}; }
    if (sharp.remake(background, backgroundScale, full)) {
        backgroundScale = full; background = swtd::picture(juce::Image::RGB, juce::jmax(1, (int)std::ceil(W * full)), juce::jmax(1, (int)std::ceil(H * full)), true);
        Graphics b(background); b.addTransform(juce::AffineTransform::scale((float)background.getWidth() / W, (float)background.getHeight() / H)); paintBackground(b, full, getLocalBounds().toFloat()); }
    g.drawImage(background, getLocalBounds().toFloat(), juce::RectanglePlacement::stretchToFit);
    sharp.draw(g, d, backgroundScale, [this](Graphics &z, float q) { paintBackground(z, q, sharp.r); });
}

void MfsPanel::sizeCaps(float d)
{
    if (!caps[0].isNull() && (std::fabs(capScale - d) < .01f || sharp.moving)) return;
    capScale = d; const int n = juce::jmax(8, juce::roundToInt(124 * d)), m = juce::jmax(8, juce::roundToInt(72 * d)); const float h = (float)set->turn.getHeight(), w = (float)set->wear.getHeight();
    for (int i = 0; i < 8; ++i) caps[(size_t)i] = art::resample(set->turn, {h * (float)i, 0, h, h}, n, n); for (int i = 0; i < 4; ++i) wears[(size_t)i] = art::resample(set->wear, {w * (float)i, 0, w, w}, m, m);
}
const juce::Image &MfsPanel::cap(int step, float d) { sizeCaps(d); return caps[(size_t)(step & 7)]; }
const juce::Image &MfsPanel::worn(int which, float d) { sizeCaps(d); return wears[(size_t)(which & 3)]; }

void MfsPanel::paintOverChildren(Graphics &g)
{
    if (view() != 0) return;
    const float d = g.getInternalContext().getPhysicalPixelScaleFactor(); const int n = juce::jmax(8, juce::roundToInt(200 * d));
    if (lamp.isNull() || (std::fabs(lampScale - d) > .01f && !sharp.moving)) { lamp = art::resample(set->led, set->led.getBounds().toFloat(), n, n); lampScale = d; }
    const auto clip = g.getClipBounds().toFloat();
    for (int i = 0; i < NLEDS; ++i) if (shown[i] > .01f) { const Rectangle<float> r(LEDS[i].x - 100, LEDS[i].y - 100, 200, 200); if (clip.intersects(r)) { g.setOpacity(shown[i]); g.drawImage(lamp, r); } }
}

void MfsPanel::timerCallback()
{
    for (auto *l : {&front, &sound}) for (auto &c : *l) if (c->isVisible()) dynamic_cast<Live *>(c.get())->poll();
    if (view() == 0) for (int i = 0; i < NLEDS; ++i) { const float v = std::round(ledLevel(i) * 32) / 32; if (v != shown[i]) { shown[i] = v; repaint((int)LEDS[i].x - 100, (int)LEDS[i].y - 100, 200, 200); } }
    if (const int i = watch.poll(proc); i >= 0 && i < NPARAM && !juce::ModifierKeys::currentModifiers.isAnyMouseButtonDown()) touched(i);
}

/* ------------------------------------------------------------------------- knobs, keys, lamps --- */
int MfsPanel::knobParam(int k) const
{
    const int o = ui(P_::U_OSC), l = ui(P_::U_LFO), a = ui(P_::U_FXA), b = ui(P_::U_FXB); const bool second = proc.value(both) < .5f && ui(P_::U_FILT) == 1;
    static const int A[5][3] = {{dlmix, dltime, dlfb}, {rvmix, rvtime, rvdamp}, {eqlo, eqlof, -1}, {eqmid, eqmidf, eqmidq}, {eqhi, eqhif, -1}}, B[5][2] = {{dist, distamt}, {charfreq, character}, {chomix, chodepth}, {phmix, phfreq}, {atomdiv, atommix}};
    switch (k) {
    case K_VOLUME: return volume; case K_RATE: return l == 0 ? l1rate : l == 1 ? l2rate : l3rate;
    case K_SHAPE: return o == 0 ? o1shape : o == 1 ? o2shape : o3shape; case K_WAVE: return o == 0 ? o1wave : o == 1 ? o2wave : o3wave; case K_SEMI: return o == 0 ? o1semi : o == 1 ? o2semi : o3semi; case K_DETUNE: return o == 2 ? o3detune : o2detune;
    case K_FM: return fm; case K_BALANCE: return balance; case K_SUB: return sub; case K_OSCVOL: return oscvol; case K_NOISE: return noise;
    case K_CUTOFF: return cut1; case K_RESO: return second ? res2 : res1; case K_ENVAMT: return second ? env2 : env1; case K_FBAL: return fbal; case K_CUTOFF2: return cut2;
    case K_FA: return fa; case K_FD: return fd; case K_FS: return fs; case K_FR: return fr; case K_AA: return aa; case K_AD: return ad; case K_AS: return as; case K_AR: return ar;
    case K_SEND: case K_TIME: case K_FEEDBACK: return A[juce::jlimit(0, 4, a)][k - K_SEND]; case K_TYPE: case K_INTENS: return B[juce::jlimit(0, 4, b)][k - K_TYPE];
    default: return page().p[k - K_V1]; }
}

const char *MfsPanel::buttonName(int b)
{
    static const char *const N[NBTNS] = {"ARP EDIT", "ARP ON", "TARGET UP", "TARGET DOWN", "MOD SELECT", "LFO EDIT", "LFO ENV", "LFO SHAPE", "LFO 1 SELECT", "LFO 2 SELECT", "LFO 3 SELECT", "OSC SELECT", "OSC MODEL", "OSC3 ON", "MONO", "SYNC", "FILTER EDIT", "FILT 1", "FILT 2", "FILTER SELECT 1", "FILTER SELECT 2", "EFFECT SELECT", "EFFECT EDIT", "EFFECT SELECT", "EFFECT EDIT", "OCTAVE DOWN", "OCTAVE UP", "UNDO", "REDO", "INIT", "MUTATE", "STORE", "BROWSE", "HOLD", "TAP", "PRESET BACK", "PRESET NEXT", "PANEL", "SOUND", "PAGE BACK", "PAGE NEXT", "VALUE DOWN", "VALUE UP"};
    return juce::isPositiveAndBelow(b, (int)NBTNS) ? N[b] : "";
}

PageDef MfsPanel::page(int *count) const { const auto v = pagesOf(juce::jlimit(0, NMENU - 1, ui(P_::U_MENU)), proc.ui); if (count) *count = (int)v.size(); return v[(size_t)juce::jlimit(0, (int)v.size() - 1, ui(P_::U_PAGE))]; }

void MfsPanel::remember(const juce::String &key)
{
    history.before(key, key, [this] { auto was = std::make_shared<Program>(proc.now()); return [this, was] { proc.apply(*was, true); }; });
}
void MfsPanel::cycle(int p, const char *n) { remember(INFO[p].id); const float v = proc.value(p) + 1; proc.set(p, v > INFO[p].hi + .5f ? INFO[p].lo : v); touched(p, n); }

void MfsPanel::press(int b, juce::Component *from)
{
    const int menu = ui(P_::U_MENU), pg = ui(P_::U_PAGE), lf = ui(P_::U_LFO), os = ui(P_::U_OSC);
    auto flip = [&](int p) { remember(INFO[p].id); proc.set(p, proc.value(p) > .5f ? 0.0f : 1.0f); touched(p); };
    auto nudge = [&](int p, int d) { if (p < 0) return; const Info &I = INFO[p]; remember(I.id); proc.set(p, proc.value(p) + (float)d * (I.kind == LIN ? (I.hi - I.lo) / (I.hi > 100 ? 127.0f : I.lo < 0 ? 128.0f : 127.0f) : 1.0f)); touched(p); };
    auto preset = [&](int d) { const int n = (int)proc.programs.size(); remember("program"); proc.setCurrentProgram((proc.getCurrentProgram() + d + n) % n); history.close(); shownAt = 0; };
    switch (b) {
    case B_ARPEDIT: open(M_ARP, menu == M_ARP ? (pg + 1) % 3 : 0); break;
    case B_ARPON: flip(arp); break;
    case B_TGTUP: open(M_MTX, menu == M_MTX ? (pg + 2) % 3 : 0); break;
    case B_TGTDOWN: open(M_MTX, menu == M_MTX ? (pg + 1) % 3 : 0); break;
    case B_SLOT: if (menu == M_MTX) setUi(P_::U_SLOT, (ui(P_::U_SLOT) + 1) % 6); open(M_MTX, menu == M_MTX ? pg : 0); break;
    case B_LFOEDIT: open(M_LFO, menu == M_LFO ? (pg + 1) % 2 : 0); break;
    case B_LFOENV: if (lf == 2) say("LFO 3", "always runs free"); else flip(lf ? l2env : l1env); break;
    case B_LFOSHAPE: cycle(lf == 0 ? l1shape : lf == 1 ? l2shape : l3shape); break;
    case B_L1: { const bool on = menu == M_L1; const int t = on ? (ui(P_::U_T1) + 1) % 6 : ui(P_::U_T1); setUi(P_::U_T1, t); setUi(P_::U_LFO, 0); open(M_L1, t < 3 ? 0 : t < 5 ? 1 : 2); break; }
    case B_L2: { const bool on = menu == M_L2; const int t = on ? (ui(P_::U_T2) + 1) % 6 : ui(P_::U_T2); setUi(P_::U_T2, t); setUi(P_::U_LFO, 1); open(M_L2, t < 3 ? 0 : t < 5 ? 1 : 2); break; }
    case B_L3: setUi(P_::U_LFO, 2); open(M_LFO, menu == M_LFO && lf == 2 ? (pg + 1) % 2 : 0); break;
    case B_OSC: if (menu == M_OSC || menu == M_MIX) setUi(P_::U_OSC, (os + 1) % 3); open(M_OSC); break;
    case B_MODEL: if (os == 2) say("OSC 3", "is always Classic"); else cycle(os ? o2model : o1model); break;
    case B_OSC3: flip(o3on); if (proc.value(o3on) > .5f) { setUi(P_::U_OSC, 2); } break;
    case B_MONO: remember("keymode"); proc.set(keymode, proc.value(keymode) > .5f ? 0.0f : 1.0f); setUi(P_::U_MENU, M_KEY); setUi(P_::U_PAGE, 0); touched(keymode); break;
    case B_SYNC: flip(oscsync); break;
    case B_FEDIT: open(M_FILT, menu == M_FILT ? (pg + 1) % 4 : 0); break;
    case B_F1: cycle(mode1); break;
    case B_F2: cycle(mode2); break;
    case B_SEL1: case B_SEL2: { const int me = b - B_SEL1; remember("both"); if (proc.value(both) > .5f) { proc.set(both, 0); setUi(P_::U_FILT, me); } else if (ui(P_::U_FILT) == me) proc.set(both, 1); else setUi(P_::U_FILT, me);
        say("FILTERS", proc.value(both) > .5f ? "1 and 2 together" : ui(P_::U_FILT) ? "Filter 2" : "Filter 1"); break; }
    case B_FXA: if (menu == M_FXA) setUi(P_::U_FXA, (ui(P_::U_FXA) + 1) % 5); open(M_FXA); break;
    case B_FXB: if (menu == M_FXB) setUi(P_::U_FXB, (ui(P_::U_FXB) + 1) % 5); open(M_FXB); break;
    case B_FXAEDIT: case B_FXBEDIT: { const int m = b == B_FXAEDIT ? M_FXA : M_FXB; int n = 1; page(&n); open(m, menu == m ? (pg + 1) % n : 0); break; }
    case B_OCTDOWN: nudge(octave, -1); break;
    case B_OCTUP: nudge(octave, 1); break;
    case B_UNDO: say("UNDO", history.undo() ? "" : "nothing left"); break;
    case B_REDO: say("REDO", history.redo() ? "" : "nothing left"); break;
    case B_INIT: remember("init"); proc.setCurrentProgram(0); history.close(); say("INIT", "a clean start"); break;
    case B_MUTATE: mutate(); break;
    case B_STORE: storeDialog(); break;
    case B_BROWSE: browse(from); break;
    case B_HOLD: flip(hold); break;
    case B_TAP: tap(); break;
    case B_PREV: preset(-1); break;
    case B_NEXT: preset(1); break;
    case B_PANEL: case B_SOUND: if (const int v = b == B_SOUND; v != view()) { setUi(P_::U_VIEW, v); juce::MessageManager::callAsync([s = juce::Component::SafePointer<MfsPanel>(this)] { if (s != nullptr) s->showView(); }); } break;
    case B_PAGEL: case B_PAGER: { int n = 1; page(&n); int m = menu, q = pg + (b == B_PAGER ? 1 : -1); if (q >= n) { m = (menu + 1) % NMENU; q = 0; } else if (q < 0) { m = (menu + NMENU - 1) % NMENU; q = (int)pagesOf(m, proc.ui).size() - 1; } open(m, q); break; }
    case B_DOWN: nudge(lastParam, -1); break;
    case B_UP: nudge(lastParam, 1); break;
    default: break; }
    timerCallback();
}

float MfsPanel::ledLevel(int i) const
{
    const int menu = ui(P_::U_MENU), lf = ui(P_::U_LFO), os = ui(P_::U_OSC); auto on = [](bool b) { return b ? 1.0f : 0.0f; }; auto v = [&](int p) { return proc.value(p); }; constexpr float DIM = .34f;
    if (i == 0) return on(menu == M_ARP); if (i == 1) return on(v(arp) > .5f);
    if (i < 8) { const int b = m1src + (i - 2) * SLOT; const bool used = v(b) > .5f && (std::fabs(v(b + 2)) + std::fabs(v(b + 4)) + std::fabs(v(b + 6))) > .004f; return menu == M_MTX && ui(P_::U_SLOT) == i - 2 ? 1.0f : used ? (menu == M_MTX ? DIM : .8f) : 0.0f; }
    if (i < 11) { const int l = i - 8; const float w = .5f + .5f * proc.lfo[l].load(); return lf == l ? .55f + .45f * w : .10f * w; }              /* (the lamps breathe with their LFO) */
    if (i < 16) { const int s = (int)v(lf == 0 ? l1shape : lf == 1 ? l2shape : l3shape); return on(juce::jmin(4, s) == i - 11); }
    if (i < 28) { const bool two = i >= 22; const int k = i - (two ? 22 : 16); static const int T[2][6] = {{l1o1, l1o2, l1pw, l1res, l1gain, l1amt}, {l2c1, l2c2, l2sh, l2fm, l2pan, l2amt}}; if (menu == (two ? M_L2 : M_L1) && ui(two ? P_::U_T2 : P_::U_T1) == k) return 1; return std::fabs(v(T[two][k])) > .004f && (k < 5 || v(two ? l2dst : l1dst) > .5f) ? .8f : 0; }
    if (i < 31) return on(os == i - 28); if (i == 31) return on(v(o3on) > .5f); if (i < 37) return on((os == 0 ? (int)v(o1model) : os == 1 ? (int)v(o2model) : 0) == i - 32);
    if (i == 37) return on(v(keymode) > .5f); if (i == 38) return on(v(oscsync) > .5f); if (i == 39) return on(menu == M_FILT);
    if (i < 50) { const int row = (i - 40) / 2; const bool right = (i - 40) & 1; const int m = (int)v(right ? mode2 : mode1); return on(right ? m + 1 == row : (m >= 4 ? row == 0 : m + 1 == row)); }
    if (i < 52) return on(v(both) > .5f || ui(P_::U_FILT) == i - 50);
    if (i < 57) { const int k = i - 52; static const int S[] = {dlmix, rvmix, eqlo, eqmid, eqhi}; return ui(P_::U_FXA) == k ? 1.0f : std::fabs(v(S[k])) > .004f ? DIM : 0.0f; }
    if (i == 57) return on(menu == M_FXA);
    if (i < 63) { const int k = i - 58; const bool a = k == 0 ? v(distamt) > .004f && v(dist) > .5f : k == 1 ? v(character) > .004f : k == 2 ? v(chomix) > .004f : k == 3 ? v(phmix) > .004f : v(atom) > .5f; return ui(P_::U_FXB) == k ? 1.0f : a ? DIM : 0.0f; }
    if (i == 63) return on(menu == M_FXB); if (i < 69) return on((int)std::lround(v(octave)) + 2 == i - 64);
    return juce::jlimit(.12f, 1.0f, .12f + 1.6f * std::sqrt(proc.level.load()));        /* the germ glows with the sound */
}

/* -------------------------------------------------------------------------------- the display --- */
void MfsPanel::touched(int p, const juce::String &n) { sayParam = p; lastParam = p; sayA = n.isNotEmpty() ? n : juce::String(INFO[p].name); shownAt = juce::Time::getMillisecondCounterHiRes(); }
void MfsPanel::say(const juce::String &a, const juce::String &b) { sayParam = -1; sayA = a; sayB = b; shownAt = juce::Time::getMillisecondCounterHiRes(); }

static juce::String wordsOf(int p, float v) { char t[40]; words(p, v, t, sizeof t); return juce::String::fromUTF8(t); }

void MfsPanel::drawStrip(Lcd &l) const
{
    juce::String n = proc.programName().fromLastOccurrenceOf(" - ", false, false); if (proc.edited()) n << " *";
    l.text(3, 2, n, -1, 122); if (juce::Time::getMillisecondCounterHiRes() - shownAt < 2500) l.text(Lcd::W - 3, 2, sayParam >= 0 ? wordsOf(sayParam, proc.value(sayParam)) : sayB, 1, 108); else l.text(Lcd::W - 3, 2, proc.category(), 1, 80);
}

void MfsPanel::draw(Lcd &l) const
{
    int n = 1; const auto pg = page(&n); const int at = juce::jlimit(0, n - 1, ui(P_::U_PAGE)); auto V = [&](int p) { return proc.value(p); };
    const juce::String right(pg.title); const int dotsW = n > 1 ? n * 6 + 3 : 0; juce::String nm = proc.programName().fromLastOccurrenceOf(" - ", false, false); if (proc.edited()) nm << " *";
    l.text(3, 2, juce::String(proc.getCurrentProgram()) + "  " + nm, -1, Lcd::W - 14 - dotsW - Lcd::width(right)); l.text(Lcd::W - 3 - dotsW, 2, right, 1); l.fill(2, 15, Lcd::W - 4, 1);
    for (int i = 0; i < (n > 1 ? n : 0); ++i) { const int x = Lcd::W - 2 - (n - i) * 6; if (i == at) l.fill(x, 5, 5, 5); else l.box(x, 5, 5, 5); }   /* (the page: one of so many) */
    if (juce::Time::getMillisecondCounterHiRes() - shownAt < 1500) {                    /* what was touched, large */
        l.text(119, 21, sayA, 0, 230); const auto b = sayParam >= 0 ? wordsOf(sayParam, V(sayParam)) : sayB; if (b.isNotEmpty()) l.text(119, 35, b, 0, 228, Lcd::width(b, 2) <= 228 ? 2 : 1);
        if (sayParam >= 0 && !INFO[sayParam].names) { const Info &I = INFO[sayParam]; const float v = (V(sayParam) - I.lo) / (I.hi - I.lo), m = I.lo < 0 ? -I.lo / (I.hi - I.lo) : 0; const int x0 = 41 + (int)(156 * juce::jmin(v, m)), x1 = 41 + (int)(156 * juce::jmax(v, m)); l.box(39, 58, 160, 5); l.fill(x0, 60, juce::jmax(1, x1 - x0), 1); l.fill(41 + (int)(155 * v), 59, 2, 3); }
        l.fill(2, 67, Lcd::W - 4, 1); for (int i = 0; i < 3; ++i) if (pg.p[i] >= 0) { l.text(41 + 78 * i, 73, wordsOf(pg.p[i], V(pg.p[i])), 0, 76); } return; }
    for (int i = 0; i < 3; ++i) if (pg.p[i] >= 0) { l.text(41 + 78 * i, 61, pg.n[i], 0, 76); l.text(41 + 78 * i, 74, wordsOf(pg.p[i], V(pg.p[i])), 0, 76); }
    const int X = 4, Wd = Lcd::W - 8, T = 19, B = 57, M = (T + B) / 2; auto plot = [&](auto f) { int py = 0; for (int i = 0; i < Wd; ++i) { const int y = juce::jlimit(T, B, juce::roundToInt((float)M - f((float)i / (float)(Wd - 1)) * (float)(B - T) * .5f)); if (i) l.line(X + i - 1, py, X + i, y); py = y; } };
    auto dots = [&](int y) { for (int x = X; x < X + Wd; x += 4) l.set(x, y); };
    switch (pg.graph) {
    case G_WAVE: {                                                  /* two cycles from the real oscillator */
        const int o = ui(P_::U_OSC); static Osc q; Rng r; q = Osc(); q.start(r, (o == 0 ? V(o1model) : o == 1 ? V(o2model) : 0) == 1 ? .31f : 0);   /* (the saws apart, as they sound) */ const float inc = 2.0f / (float)Wd, sh = V(o == 0 ? o1shape : o == 1 ? o2shape : o3shape), w = V(o == 0 ? o1wave : o == 1 ? o2wave : o3wave); const int m = o == 0 ? (int)V(o1model) : o == 1 ? (int)V(o2model) : 0, tb = (int)V(o ? o2table : o1table); const float fo = (V(o ? o2formant : o1formant)) / 12;
        std::vector<float> y((size_t)Wd); float pk = .01f; for (int i = -Wd / 2; i < Wd; ++i) { float x; switch (m) { case 1: x = q.hyper(inc, sh, w, 0, V(oscsync) > .5f ? std::exp2(V(fm) * 3) : 1); break; case 2: x = q.wave(*bank, inc, tb, sh, w, 0); break; case 3: x = q.grain(*bank, inc, tb, sh, std::exp2(fo + w * 2), 0); break; case 4: x = q.formant(*bank, inc, tb, sh, 420 * std::exp2(fo + w * 2) * .5f, inc > 0 ? 440 / inc * .25f : 48000, 0); break; default: x = q.classic(*bank, inc, sh, w, 0, -1); } if (i >= 0) { y[(size_t)i] = x; pk = juce::jmax(pk, std::fabs(x)); } }
        dots(M); plot([&](float t) { return y[(size_t)juce::jlimit(0, Wd - 1, juce::roundToInt(t * (float)(Wd - 1)))] / pk * .94f; }); if (o == 2 && V(o3on) < .5f) l.text(119, M - 5, " OFF ", 0); break; }
    case G_FILT: {                                                  /* both filters, 20 Hz to 20 kHz */
        auto H = [&](int m, float c, float res, std::complex<float> s) -> std::complex<float> { const float f0 = 75.3f * std::exp2(juce::jlimit(-20.0f, 132.0f, c) * .0655f); s /= f0; if (m >= 4) { const auto p1 = 1.0f / (1.0f + s), k = p1 * p1 * p1 * p1; auto y = p1; for (int i = 5; i <= m; ++i) y *= p1; const float R = res * 3.9f; return y * (1 + .55f * R) / (1.0f + R * k); } const float k = 1.3666f * std::pow(1 - res, 1.35f) + .05f; const auto D = s * s + k * s + 1.0f; return m == 0 ? 1.0f / D : m == 1 ? s * s / D : m == 2 ? std::sqrt(k) * s / D : (s * s + 1.0f) / D; };
        const float r1 = V(res1), r2 = V(both) > .5f ? r1 : V(res2), c1 = V(cut1), c2 = (V(cutlink) > .5f ? c1 : 64) + V(cut2); const int rt = (int)V(routing); dots(T + 12);
        plot([&](float t) { const std::complex<float> s(0, 20 * std::pow(1000.0f, t)); const auto a = H((int)V(mode1), c1, r1, s), b = H((int)V(mode2), c2, r2, s); const float g = std::abs(rt == 0 ? a * b : rt == 1 ? a * H((int)V(mode1), c1, 0, s) * b : (a + b) * .5f); return juce::jlimit(-1.0f, 1.0f, .37f + 20 * std::log10(juce::jmax(1e-5f, g)) / 34); }); break; }
    case G_ENV: {
        auto env = [&](int a, int d, int s, int r, bool dashed) { const float A = V(a) * 50, D = 6 + V(d) * 60, R = 6 + V(r) * 50, S = V(s); int px = 0, py = 0; for (int i = 0; i < Wd; ++i) { const float x = (float)i; float y; if (x < A) y = x / juce::jmax(1.0f, A); else if (x < 160) y = S + (1 - S) * std::exp(-(x - A) / D * 3); else y = (S + (1 - S) * std::exp(-(160 - A) / D * 3)) * std::exp(-(x - 160) / R * 3); const int q = B - juce::roundToInt(y * (float)(B - T)); if (i && (!dashed || i % 6 < 3)) l.line(X + px, py, X + i, q); px = i; py = q; } };
        env(aa, ad, as, ar, false); env(fa, fd, fs, fr, true); l.text(X + Wd, T, "- amp", 1); l.text(X + Wd, T + 12, ".. filter", 1); break; }
    case G_LFO: {
        const int f = ui(P_::U_MENU) == M_L1 ? 0 : ui(P_::U_MENU) == M_L2 ? 1 : ui(P_::U_LFO), sh = (int)V(f == 0 ? l1shape : f == 1 ? l2shape : l3shape); Lfo q; Rng r; q.a = .4f; q.b = -.7f; const float c = f == 0 ? V(l1cont) : f == 1 ? V(l2cont) : 0; const bool e = f < 2 && V(f ? l2env : l1env) > .5f; std::vector<float> y((size_t)Wd); for (auto &x : y) x = q.run((e ? 1.0f : 2.0f) / (float)Wd, sh, c, e, r);
        dots(M); plot([&](float t) { return y[(size_t)juce::jlimit(0, Wd - 1, (int)(t * (float)(Wd - 1)))] * .92f; }); break; }
    case G_MTX: { const int b = m1src + ui(P_::U_SLOT) * SLOT; for (int t = 0; t < 3; ++t) { const int y = 19 + t * 13; l.text(16, y, t == 0 ? wordsOf(b, V(b)) : juce::String(), -1, 74); l.text(94, y, ">", -1); l.text(108, y, wordsOf(b + 1 + t * 2, V(b + 1 + t * 2)), -1, 88); l.text(232, y, wordsOf(b + 2 + t * 2, V(b + 2 + t * 2)), 1); if (t == at) l.flip(104, y - 2, 131, 14); } break; }
    case G_ARP: { static const char *const PT[8] = {"xxxxxxxxxxxxxxxx", "x.ooxx.oox.oox.oo", ".x.x.x.x.x.x.x.x", "x..x..x.x..x..x.", "xoxoxooxoxoooxoo", "xx.xx.x.xx.x.xxx", "x..x..x..x..x.o.", "x.o..x.ox..o.xo."}; const char *t = PT[(int)V(arppat)]; for (int i = 0; i < 16; ++i) { const int x = 8 + i * 14, h = t[i] == 'x' ? 26 : t[i] == 'o' ? 15 : 2; l.fill(x, 53 - h, juce::jmax(2, (int)(12 * V(arpgate))), h); } l.fill(4, 55, Wd, 1); if (V(arp) < .5f) l.text(230, 19, "OFF", 1); break; }
    default: for (int i = 0; i < 3; ++i) if (const int p = pg.p[i]; p >= 0) { const Info &I = INFO[p]; const float v = (V(p) - I.lo) / juce::jmax(.001f, I.hi - I.lo), m = I.lo < 0 && I.kind == LIN ? -I.lo / (I.hi - I.lo) : 0; const int x = 6 + 78 * i; l.box(x, 34, 70, 11); const int x0 = x + 2 + (int)(66 * juce::jmin(v, m)), x1 = x + 2 + (int)(66 * juce::jmax(v, m)); l.fill(x0, 36, juce::jmax(2, x1 - x0), 7); } }
}

/* --------------------------------------------------------------------------------- programs --- */
void MfsPanel::browse(juce::Component *from)
{
    juce::PopupMenu m; juce::String cat = "\x01"; m.addSectionHeader("TO LEARN FROM");
    for (size_t i = 0; i < proc.programs.size(); ++i) { auto &p = proc.programs[i]; if (p.file != juce::File() && p.cat != cat) { m.addSectionHeader(p.cat); cat = p.cat; } m.addItem((int)i + 1, p.name, true, proc.getCurrentProgram() == (int)i); }
    m.addSeparator(); m.addItem(10001, "Store as my own..."); m.addItem(10002, "Open the program folder"); m.addItem(10003, "Read the folder again");
    m.addSeparator(); m.addItem(10004, "MPE (switches itself on)", true, proc.mpeOn.load()); proc.mpeSlide.addTo(m, 900200, true); m.addItem(10005, "PANIC: everything quiet");
    const auto opt = inside(from != nullptr ? from : this);
    m.showMenuAsync(opt, [s = juce::Component::SafePointer<MfsPanel>(this)](int r) {
        if (s == nullptr || r <= 0) return;
        if (r == 10001) s->storeDialog(); else if (r == 10002) { auto f = MfsProcessor::programFolder(); f.createDirectory(); f.startAsProcess(); } else if (r == 10003) s->proc.loadPrograms(); else if (r == 10004) s->proc.mpeOn = !s->proc.mpeOn.load(); else if (r == 10005) s->proc.panic(); else if (s->proc.mpeSlide.handle(r, 900200)) {}
        else { s->remember("program"); s->proc.setCurrentProgram(r - 1); s->history.close(); s->shownAt = 0; } });
}

/* menus and the STORE window open inside the plugin's window: one of their own can lie behind the host's plugin window, unseen */
juce::PopupMenu::Options MfsPanel::inside(juce::Component *at)
{
    auto o = juce::PopupMenu::Options().withTargetComponent(at); if (auto *ed = at->findParentComponentOfClass<juce::AudioProcessorEditor>()) o = o.withParentComponent(ed); return o;
}

/* the name for a sound of one's own, asked for on the panel itself: no window of its own anywhere */
class MfsPanel::StoreBox : public juce::Component
{
public:
    StoreBox(art::Set &a, const juce::String &name) : pics(a)
    {
        edit.setText(name, false); edit.setInputRestrictions(40); edit.setJustification(juce::Justification::centredLeft); edit.setColour(juce::TextEditor::backgroundColourId, Colour(0xffa3c4c5)); edit.setColour(juce::TextEditor::textColourId, Colour(0xff202c34)); edit.setColour(juce::TextEditor::highlightColourId, Colour(0xff202c34)); edit.setColour(juce::TextEditor::highlightedTextColourId, Colour(0xffa3c4c5)); edit.setColour(juce::TextEditor::outlineColourId, Colour(0xff0f1112)); edit.setColour(juce::TextEditor::focusedOutlineColourId, Colour(0xff0f1112)); edit.setColour(juce::CaretComponent::caretColourId, Colour(0xff202c34)); edit.setTitle("Name");
        edit.onReturnKey = [this] { done(true); }; edit.onEscapeKey = [this] { done(false); }; addAndMakeVisible(edit);
        for (auto *b : {&yes, &no}) { b->setLookAndFeel(&letters); b->setColour(juce::TextButton::buttonColourId, art::PLATE.brighter(.12f)); b->setColour(juce::TextButton::textColourOffId, art::WHITE); addAndMakeVisible(b); } yes.onClick = [this] { done(true); }; no.onClick = [this] { done(false); };
    }
    std::function<void(juce::String)> onDone;                       /* (empty: not stored) */
    void begin() { edit.grabKeyboardFocus(); edit.selectAll(); }
    juce::String text() const { return edit.getText(); }
    void done(bool ok) { const auto n = ok ? edit.getText().trim() : juce::String(); if (ok && n.isEmpty()) { begin(); return; } juce::MessageManager::callAsync([s = juce::Component::SafePointer<StoreBox>(this), n] { if (s != nullptr && s->onDone) s->onDone(n); }); }
    Rectangle<int> plate() const { return Rectangle<int>(juce::jmin(getWidth() - 20, 380), juce::jmin(getHeight() - 10, 150)).withCentre(getLocalBounds().getCentre()); }
    void paint(Graphics &g) override
    {
        g.fillAll(juce::Colours::black.withAlpha(.55f)); const auto r = plate().toFloat(); g.setColour(art::PLATE); g.fillRoundedRectangle(r, 8); g.setColour(art::WHITE); g.drawRoundedRectangle(r.reduced(1), 8, 2);
        art::line(g, pics.font(14), "STORE: NAME YOUR SOUND", r.withHeight(38).reduced(14, 0), juce::Justification::centred);
    }
    void resized() override { auto r = plate().reduced(18, 14); r.removeFromTop(24); edit.setFont(pics.font(17)); edit.applyFontToAllText(pics.font(17)); edit.setBounds(r.removeFromTop(34)); auto k = r.removeFromBottom(30); yes.setBounds(k.removeFromLeft(k.getWidth() / 2).withTrimmedRight(5)); no.setBounds(k.withTrimmedLeft(5)); }
    void mouseDown(const juce::MouseEvent &e) override { if (!plate().contains(e.getPosition())) done(false); }
    ~StoreBox() override { yes.setLookAndFeel(nullptr); no.setLookAndFeel(nullptr); }
private:
    struct Letters : juce::LookAndFeel_V4 { art::Set &s; explicit Letters(art::Set &a) : s(a) {} juce::Font getTextButtonFont(juce::TextButton &, int) override { return s.font(13); } };
    art::Set &pics; Letters letters{pics}; juce::TextEditor edit; juce::TextButton yes{"STORE"}, no{"CANCEL"};
};

void MfsPanel::storeDialog()
{
    auto *ed = findParentComponentOfClass<juce::AudioProcessorEditor>(); if (dialog != nullptr || ed == nullptr) return;
    auto box = std::make_unique<StoreBox>(*set, proc.programName().fromLastOccurrenceOf(" - ", false, false)); ed->addAndMakeVisible(*box); box->setBounds(ed->getLocalBounds()); box->begin();
    box->onDone = [this](juce::String n) { if (n.isNotEmpty()) say(proc.store(n) >= 0 ? "STORED" : "COULD NOT STORE", n); const auto gone = std::move(dialog); };
    dialog = std::move(box);
}
void MfsPanel::placeDialog() { if (dialog != nullptr) if (auto *ed = dialog->getParentComponent()) dialog->setBounds(ed->getLocalBounds()); }

/* a small random step away from the sound as it is; UNDO goes back */
void MfsPanel::mutate()
{
    static const int KEEP[] = {volume, limit, hold, tempo, bend_, octave, o1semi, o2semi, o3semi, porta, aa, ar, arpgate, arpswing, uspread, keymode, unison, arp, arpmode, arpoct, arprate, arppat, atom, cutlink, both, eqlo, eqmid, eqhi, dlmix, rvmix, dlfb, phfb, chofb, l1o1, l1o2, envp2};
    remember("mutate"); for (int i = 0; i < NPARAM; ++i) { if (std::find(std::begin(KEEP), std::end(KEEP), i) != std::end(KEEP) || (i >= m1src && i < m6src + SLOT)) continue; const Info &I = INFO[i];
        if (I.kind == LIN) { if (I.lo < 0 && std::fabs(proc.value(i)) < .004f && random.nextFloat() < .8f) continue; const float g = (random.nextFloat() + random.nextFloat() + random.nextFloat()) * .667f - 1; proc.set(i, proc.value(i) + g * .16f * (I.hi - I.lo) * (i == cut1 ? .8f : 1)); }
        else if ((i == o1table || i == o2table || i == sat || i == l1shape || i == l2shape || i == subshape || i == o2model) && random.nextFloat() < .22f) proc.set(i, I.lo + (float)random.nextInt((int)(I.hi - I.lo) + 1)); }
    if (proc.value(cut1) < 30) proc.set(cut1, 30); history.close(); say("MUTATE", "it is spreading");
}

void MfsPanel::tap()
{
    if (proc.hostBpm.load() > 0) { say("TAP", "the host sets the tempo"); return; }
    const double t = juce::Time::getMillisecondCounterHiRes(); if (!taps.empty() && t - taps.back() > 1500) taps.clear(); taps.push_back(t); if (taps.size() > 5) taps.erase(taps.begin());
    if (taps.size() > 1) { remember("tempo"); proc.set(tempo, (float)(60000.0 * (double)(taps.size() - 1) / (taps.back() - taps.front()))); } touched(tempo);
}

swtd::Found findTip(juce::Component &c)
{
    if (auto *k = dynamic_cast<Control *>(&c)) return k->tip(); if (auto *b = dynamic_cast<Button *>(&c)) return b->tip();
    if (dynamic_cast<Display *>(&c)) { swtd::Found f; f.label = "DISPLAY"; return f; } return {};
}

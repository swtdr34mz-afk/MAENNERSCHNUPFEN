/* SPDX-License-Identifier: MPL-2.0
 * The front panel (2560 x 1080 units, scaled to the window) and the SOUND view, which has every parameter on one page. */
#pragma once
#include "PluginProcessor.h"
#include "Art.h"
#include "Lcd.h"
#include "Pages.h"
#include "SectionZoom.h"
#include "SwtdGesture.h"
#include "SwtdHelp.h"
#include "SwtdUndo.h"

class MfsPanel : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = PANEL_W, H = PANEL_H;
    enum Knobs { K_VOLUME, K_RATE, K_SHAPE, K_WAVE, K_SEMI, K_DETUNE, K_FM, K_BALANCE, K_SUB, K_OSCVOL, K_NOISE, K_CUTOFF, K_RESO, K_ENVAMT, K_FBAL, K_CUTOFF2, K_FA, K_FD, K_FS, K_FR, K_AA, K_AD, K_AS, K_AR, K_SEND, K_TIME, K_FEEDBACK, K_TYPE, K_INTENS, K_V1, K_V2, K_V3, NKNOBS };
    enum Btns { B_ARPEDIT, B_ARPON, B_TGTUP, B_TGTDOWN, B_SLOT, B_LFOEDIT, B_LFOENV, B_LFOSHAPE, B_L1, B_L2, B_L3, B_OSC, B_MODEL, B_OSC3, B_MONO, B_SYNC, B_FEDIT, B_F1, B_F2, B_SEL1, B_SEL2, B_FXA, B_FXAEDIT, B_FXB, B_FXBEDIT, B_OCTDOWN, B_OCTUP, B_UNDO, B_REDO, B_INIT, B_MUTATE, B_STORE, B_BROWSE, B_HOLD, B_TAP, B_PREV, B_NEXT, B_PANEL, B_SOUND, B_PAGEL, B_PAGER, B_DOWN, B_UP, NBTNS };
    static constexpr int NLEDS = 70;
    explicit MfsPanel(MfsProcessor &);
    ~MfsPanel() override;
    void paint(juce::Graphics &) override;
    void paintOverChildren(juce::Graphics &) override;

    MfsProcessor &proc;
    swtd::History history;
    szoom::Sharp sharp;
    std::vector<szoom::Section> sections() const;
    std::function<void()> viewChanged;
    int view() const { return ui(MfsProcessor::U_VIEW); }

    int knobParam(int k) const;                                     /* what a knob turns at the moment, or -1 */
    void press(int b, juce::Component *from = nullptr);
    static const char *buttonName(int b);
    void remember(const juce::String &key);                         /* (ahead of a change: for UNDO) */
    void touched(int p, const juce::String &name = {});             /* name and value on the display for a moment */
    void say(const juce::String &a, const juce::String &b = {});
    void draw(Lcd &) const;                                         /* the display as it is now */
    void drawStrip(Lcd &) const;                                    /* the SOUND view's: one line */
    void browse(juce::Component *from);
    static juce::PopupMenu::Options inside(juce::Component *at);
    juce::Component *storing() const { return dialog.get(); }
    void placeDialog();
    void tick() { timerCallback(); }
    art::Set &pictures() { return *set; }
    float ledLevel(int i) const;
    /* a knob's cap with its ribs at this angle, and its wear, at the window's size */
    const juce::Image &cap(int step, float density), &worn(int which, float density);

private:
    int ui(int i) const { return proc.ui[i].load(); }
    void setUi(int i, int v) { proc.ui[i] = v; }
    void open(int menu, int page = 0) { setUi(MfsProcessor::U_MENU, menu); setUi(MfsProcessor::U_PAGE, page); shownAt = 0; }
    PageDef page(int *count = nullptr) const;
    void cycle(int p, const char *name = nullptr);
    void mutate(); void tap(); void storeDialog(); void showView();
    void timerCallback() override;
    void paintBackground(juce::Graphics &, float density, juce::Rectangle<float> part);
    juce::SharedResourcePointer<art::Set> set;
    std::shared_ptr<const mfs::Bank> bank{mfs::Bank::get()};
    std::vector<std::unique_ptr<juce::Component>> front, sound;
    juce::Image background; float backgroundScale = 0; int backgroundView = -1;
    juce::Image lamp; float lampScale = 0;
    std::array<juce::Image, 8> caps; std::array<juce::Image, 4> wears; float capScale = 0;
    void sizeCaps(float density);
    float shown[NLEDS] = {};
    juce::String sayA, sayB; int sayParam = -1; double shownAt = 0; int lastParam = mfs::cut1;
    swtd::ParamWatch watch;
    std::vector<double> taps;
    juce::Random random;
    class StoreBox; std::unique_ptr<juce::Component> dialog;
};

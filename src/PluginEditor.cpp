/* SPDX-License-Identifier: MPL-2.0 */
#include "PluginEditor.h"
swtd::Found findTip(juce::Component &);

MfsEditor::MfsEditor(MfsProcessor &p) : AudioProcessorEditor(&p), proc(p), panel(p)
{
    addAndMakeVisible(panel); zoom.setSections(panel.sections()); panel.viewChanged = [this] { if (zoom.zoomedSection() >= 0) zoom.zoomTo(-1); zoom.setSections(panel.sections()); };
    /* never larger than the screen; the first time at most its own size and ~70 % of the screen, after that as it was left */
    const double W = PANEL_W, H = PANEL_H; auto area = juce::Rectangle<int>(0, 0, 1920, 1080); if (auto *d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) area = d->userBounds.toNearestInt();
    const double fit = juce::jlimit(.3, 1.5, juce::jmin((area.getWidth() - 40) / W, (area.getHeight() - 90) / H)), first = juce::jmin(1.0, .7 * area.getWidth() / W, .7 * area.getHeight() / H), kept = proc.uiScale; const bool was = proc.uiScaleSet;
    setResizable(true, true); setResizeLimits((int)(W * .3), (int)(H * .3), (int)(W * juce::jmax(.4, fit)), (int)(H * juce::jmax(.4, fit))); getConstrainer()->setFixedAspectRatio(W / H);
    const double s = juce::jlimit(.3, fit, was ? kept : winsize::last(MFS_NAME, first)); sized = true; setSize((int)std::lround(W * s), (int)std::lround(H * s));
    help.withManual(kManual, MFS_NAME); addAndMakeVisible(help); placeHelp(); help.setAlpha(0); help.kofiButton().setAlpha(0);   /* (both are printed on the panel) */
    swtd::fitToScreen(*this);
    tips.setFinder([](juce::Component &c, juce::Point<int>) { return findTip(c); });
    if (welcome::pending(MFS_NAME)) {
        welcome::Card::Info i; i.plugin = MFS_NAME; i.title = juce::String::fromUTF8("MÄNNERSCHNUPFEN"); i.glow = art::RED; for (size_t k = 1; k < mfs::factory().size(); ++k) i.signature.add(juce::String(mfs::factory()[k].name).fromFirstOccurrenceOf("SIGNATURE ", false, false));
        card = std::make_unique<welcome::Card>(i); card->onClose = [s = juce::Component::SafePointer<MfsEditor>(this)] { if (s != nullptr) s->card.reset(); }; addAndMakeVisible(*card); card->setBounds(getLocalBounds()); }
}
void MfsEditor::placeHelp() { help.kofiAt(2404.0f / PANEL_W, 62.0f / PANEL_H); help.place(2458.0f / PANEL_W, 62.0f / PANEL_H, 36.0f / PANEL_W); }
void MfsEditor::resized()
{
    if (card != nullptr) card->setBounds(getLocalBounds());
    placeHelp(); zoom.resized(); panel.placeDialog(); if (!sized) return;
    const float s = (float)getWidth() / (float)PANEL_W; proc.uiScale = s; proc.uiScaleSet = true; winsize::remember(MFS_NAME, s);
}
juce::AudioProcessorEditor *MfsProcessor::createEditor() { return new MfsEditor(*this); }

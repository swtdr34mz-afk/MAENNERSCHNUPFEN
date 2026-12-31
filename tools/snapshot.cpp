/* SPDX-License-Identifier: MPL-2.0
 * A picture of the editor without a window:  MfsShot out.png scale program view menu page [x y w h]   (view 1: SOUND; section zoom: x = the section, y = -1) */
#include "PluginEditor.h"
int main(int argc, char **argv)
{
    juce::ScopedJuceInitialiser_GUI gui; auto num = [&](int i, int d) { return argc > i ? std::atoi(argv[i]) : d; };
    const float scale = argc > 2 ? (float)std::atof(argv[2]) : 1.0f;
    MfsProcessor proc; welcome::seen(MFS_NAME); proc.setCurrentProgram(num(3, 0)); proc.ui[MfsProcessor::U_VIEW] = num(4, 0); proc.ui[MfsProcessor::U_MENU] = num(5, 0); proc.ui[MfsProcessor::U_PAGE] = num(6, 0);
    if (auto *o = std::getenv("UI")) { int k, v; for (auto &t : juce::StringArray::fromTokens(o, ",", "")) if (std::sscanf(t.toRawUTF8(), "%d=%d", &k, &v) == 2) proc.ui[k] = v; }
    proc.setPlayConfigDetails(0, 2, 48000.0, 512); proc.prepareToPlay(48000.0, 512); juce::AudioBuffer<float> b(2, 512); juce::MidiBuffer m; for (int n : {45, 57, 64}) m.addEvent(juce::MidiMessage::noteOn(1, n, .9f), 0); for (int i = 0; i < 60; ++i) { proc.processBlock(b, m); m.clear(); }
    std::unique_ptr<juce::AudioProcessorEditor> ed(proc.createEditor()); const double t0 = juce::Time::getMillisecondCounterHiRes();
    const bool zoom = num(8, 0) == -1; ed->setSize(juce::roundToInt(PANEL_W * (zoom ? scale : 1)), juce::roundToInt(PANEL_H * (zoom ? scale : 1))); auto &pn = dynamic_cast<MfsEditor *>(ed.get())->getPanel(); if (auto *pr = std::getenv("PRESS")) for (auto &t : juce::StringArray::fromTokens(pr, ",", "")) pn.press(t.getIntValue()); if (zoom) dynamic_cast<MfsEditor *>(ed.get())->getZoom().zoomTo(num(7, 0));
    juce::Rectangle<int> r = ed->getLocalBounds(); if (argc > 10) r = {num(7, 0), num(8, 0), num(9, 0), num(10, 0)}; const float k = zoom ? 1 : scale;
    juce::Image img(juce::Image::RGB, (int)((float)r.getWidth() * k), (int)((float)r.getHeight() * k), true); { juce::Graphics g(img); g.addTransform(juce::AffineTransform::translation((float)-r.getX(), (float)-r.getY()).scaled(k)); ed->paintEntireComponent(g, true); }
    std::fprintf(stderr, "drawn in %.0f ms\n", juce::Time::getMillisecondCounterHiRes() - t0); { juce::Image i2(juce::Image::RGB, img.getWidth(), img.getHeight(), true); juce::Graphics g(i2); g.addTransform(juce::AffineTransform::translation((float)-r.getX(), (float)-r.getY()).scaled(k)); const double t1 = juce::Time::getMillisecondCounterHiRes(); for (int i = 0; i < 5; ++i) ed->paintEntireComponent(g, true); std::fprintf(stderr, "again: %.1f ms\n", (juce::Time::getMillisecondCounterHiRes() - t1) / 5); }
    auto f = juce::File::getCurrentWorkingDirectory().getChildFile(argc > 1 ? argv[1] : "shot.png"); f.deleteFile(); juce::FileOutputStream os{f}; juce::PNGImageFormat().writeImageToStream(img, os); return 0;
}

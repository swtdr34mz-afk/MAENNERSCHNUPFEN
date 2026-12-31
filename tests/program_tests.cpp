/* SPDX-License-Identifier: MPL-2.0
 * The plugin round the engine: every key and page of the panel, UNDO, the player's own programs, the project, MIDI. */
#include "PluginEditor.h"
static int bad = 0;
#define OK(c, ...) do { const bool ok_ = (c); std::printf("%s  ", ok_ ? "ok  " : "FAIL"); std::printf(__VA_ARGS__); std::puts(""); bad += !ok_; } while (0)
using namespace mfs;
static float play(MfsProcessor &p, juce::MidiBuffer m, int blocks) { juce::AudioBuffer<float> b(2, 512); float pk = 0; for (int i = 0; i < blocks; ++i) { p.processBlock(b, m); m.clear(); pk = juce::jmax(pk, b.getMagnitude(0, 512)); } return pk; }
int main()
{
    juce::ScopedJuceInitialiser_GUI gui; auto keep = Bank::get();
    { std::array<int, NPARAM> n{}; for (auto &g : soundGroups()) for (auto &r : g.rows) ++n[(size_t)r.p]; for (int i = m1src; i < m1src + 6 * SLOT; ++i) ++n[(size_t)i]; int miss = 0; for (int i = 0; i < NPARAM; ++i) if (n[(size_t)i] != 1) { ++miss; std::printf("      %s is there %d times\n", INFO[i].id, n[(size_t)i]); } OK(!miss, "the SOUND view has all %d parameters, each once", (int)NPARAM); }
    MfsProcessor p; welcome::seen(MFS_NAME); p.setPlayConfigDetails(0, 2, 48000, 512); p.prepareToPlay(48000, 512);
    OK(p.programs.size() >= 4 && p.programs[0].name == "INIT" && !p.edited(), "opens with INIT, untouched");
    { std::unique_ptr<juce::AudioProcessorEditor> ed(p.createEditor()); auto &pn = dynamic_cast<MfsEditor *>(ed.get())->getPanel(); juce::Image im(juce::Image::RGB, 400, 170, true); juce::Random r(5);
        int wrong = 0; std::set<int> seen; for (int m = 0; m < NMENU; ++m) for (int o = 0; o < 5; ++o) { p.ui[MfsProcessor::U_OSC] = o % 3; p.ui[MfsProcessor::U_LFO] = o % 3; p.ui[MfsProcessor::U_FXA] = o; p.ui[MfsProcessor::U_FXB] = o; for (auto &g : pagesOf(m, p.ui)) for (int k = 0; k < 3; ++k) { if (g.p[k] >= (int)NPARAM) ++wrong; if (g.p[k] >= 0 && Lcd::width(g.n[k]) > 76) { ++wrong; std::printf("      too long for the display: %s\n", g.n[k]); } } }
        OK(!wrong, "every page of the display holds real parameters and fits");
        for (int round = 0; round < 700; ++round) { int b = r.nextInt(MfsPanel::NBTNS); if (b == MfsPanel::B_STORE || b == MfsPanel::B_BROWSE) continue; pn.press(b); if (round % 9 == 0) { juce::Graphics g(im); g.addTransform(juce::AffineTransform::scale(400.0f / (float)ed->getWidth())); ed->paintEntireComponent(g, true); play(p, {}, 1); juce::MessageManager::getInstance()->runDispatchLoopUntil(2); } }
        OK(true, "700 keys pressed at random, in both views");
        p.ui[MfsProcessor::U_VIEW] = 0; p.setCurrentProgram(1); pn.history.clear(); const auto a = p.now(); pn.press(MfsPanel::B_MUTATE); const bool changed = p.edited(); pn.press(MfsPanel::B_UNDO); const auto b = p.now(); float d = 0; for (int i = 0; i < NPARAM; ++i) if (isSound(i)) d = juce::jmax(d, std::fabs(a.v[(size_t)i] - b.v[(size_t)i])); OK(changed && d < .01f && !p.edited(), "MUTATE changes the sound, UNDO brings it back"); pn.press(MfsPanel::B_REDO); OK(p.edited(), "REDO"); }
    { p.setCurrentProgram(2); p.set(cut1, 77); p.set(o1table, 13); const auto a = p.now(); const int at = p.store("Test Cold"); p.setCurrentProgram(0); p.setCurrentProgram(at); const auto b = p.now(); float d = 0; for (int i = 0; i < NPARAM; ++i) if (isSound(i)) d = juce::jmax(d, std::fabs(a.v[(size_t)i] - b.v[(size_t)i])); OK(at >= 4 && d < .01f && b.name == "Test Cold", "a stored sound comes back as it was"); p.programs[(size_t)at].file.deleteFile(); p.loadPrograms(); }
    { p.setCurrentProgram(1); p.set(res1, .61f); p.ui[MfsProcessor::U_MENU] = 5; juce::MemoryBlock m; p.getStateInformation(m); MfsProcessor q; q.setStateInformation(m.getData(), (int)m.getSize()); OK(std::fabs(q.value(res1) - .61f) < .001f && q.programName() == p.programName() && q.ui[MfsProcessor::U_MENU] == 5, "the project keeps sound, name and page"); }
    for (int f = 0; f < 4; ++f) { MfsProcessor q; q.setPlayConfigDetails(0, 2, 48000, 512); q.prepareToPlay(48000, 512); q.setCurrentProgram(f); OK(play(q, {}, 60) == 0, "%s makes no sound by itself", q.programs[(size_t)f].name.toRawUTF8()); juce::MidiBuffer m; for (int n : {45, 52, 57, 60, 64, 69, 72, 76}) m.addEvent(juce::MidiMessage::noteOn(1, n, .9f), 0);
        const double t = juce::Time::getMillisecondCounterHiRes(); const float pk = play(q, m, 400); const double ms = juce::Time::getMillisecondCounterHiRes() - t; juce::MidiBuffer o; o.addEvent(juce::MidiMessage::allNotesOff(1), 0); play(q, o, 1500); OK(pk > .05f && pk <= .709f && play(q, {}, 20) < 1e-4f, "   eight keys: peak %.2f, %.0f %% of one core here, silent afterwards", pk, ms / (400 * 512 / 48.0) * 100); }
    { MfsProcessor q; q.setPlayConfigDetails(0, 2, 48000, 512); q.prepareToPlay(48000, 512); juce::MidiBuffer m; m.addEvent(juce::MidiMessage::noteOn(2, 60, .8f), 0); m.addEvent(juce::MidiMessage::noteOn(3, 67, .8f), 1); play(q, m, 5); OK(q.mpeOn.load(), "MPE switches itself on"); juce::MidiBuffer o; o.addEvent(juce::MidiMessage::noteOff(2, 60), 0); o.addEvent(juce::MidiMessage::noteOff(3, 67), 0); play(q, o, 400); OK(q.voices == 0, "and no note hangs"); }
    std::puts(bad ? "FAILED" : "all good"); return bad != 0;
}

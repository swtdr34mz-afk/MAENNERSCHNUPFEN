/* SPDX-License-Identifier: MPL-2.0 */
#include "PluginProcessor.h"
#include "SwtdFolder.h"
#include "SwtdGesture.h"
#include "SwtdPresets.h"
#include "SwtdWelcome.h"
using namespace mfs;

juce::AudioProcessorValueTreeState::ParameterLayout MfsProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (int i = 0; i < NPARAM; ++i) {
        const Info &I = INFO[i]; const juce::ParameterID id{I.id, 1};
        auto text = [i](float v, int) { char t[40]; words(i, v, t, sizeof t); return juce::String::fromUTF8(t); };
        if (I.kind == LIN)
            l.add(std::make_unique<juce::AudioParameterFloat>(id, I.name, juce::NormalisableRange<float>(I.lo, I.hi), I.def, juce::AudioParameterFloatAttributes().withStringFromValueFunction(text)));
        else
            l.add(std::make_unique<juce::AudioParameterInt>(id, I.name, (int)I.lo, (int)I.hi, (int)I.def,
                                                            juce::AudioParameterIntAttributes().withStringFromValueFunction([text](int v, int n) { return text((float)v, n); })
                                                                .withValueFromStringFunction([i](const juce::String &s) {
                                                                    const Info &J = INFO[i];
                                                                    if (J.names) for (int k = (int)J.lo; k <= (int)J.hi; ++k) if (s.trim().equalsIgnoreCase(J.names[k])) return k;
                                                                    return i == limit && s.trim().equalsIgnoreCase("off") ? 32 : s.getIntValue(); })));
    }
    return l;
}

MfsProcessor::MfsProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)), apvts(*this, nullptr, MFS_NAME, layout())
{
    for (int i = 0; i < NPARAM; ++i) { prm[i] = apvts.getParameter(INFO[i].id); raw[i] = apvts.getRawParameterValue(INFO[i].id); }
    welcome::firstRun(MFS_NAME, false);
    loadPrograms();
}

void MfsProcessor::set(int i, float v)
{
    auto *p = prm[i]; const float n = p->convertTo0to1(juce::jlimit(INFO[i].lo, INFO[i].hi, v));
    if (n == p->getValue()) return;
    swtd::gestureBegin(p); p->setValueNotifyingHost(n); swtd::gestureEnd(p);
}

/* ------------------------------------------------------------------ programs --- */
juce::File MfsProcessor::programFolder() { return swtd::folder::of(MFS_NAME).getChildFile("Programs"); }

static Program blank(const juce::String &n, const juce::String &c) { Program p; p.name = n; p.cat = c; for (int i = 0; i < NPARAM; ++i) p.v[(size_t)i] = INFO[i].def; return p; }

void MfsProcessor::loadPrograms()
{
    std::vector<Program> all;
    for (auto &f : factory()) { auto p = blank(f.name, f.cat); for (auto &s : f.set) p.v[(size_t)s.id] = s.v; all.push_back(p); }
    for (auto &e : swtd::presets::scan(programFolder(), "*.schnupfen"))
        if (auto x = juce::XmlDocument::parse(e.file)) {
            auto p = blank(x->getStringAttribute("name", e.file.getFileNameWithoutExtension()), x->getStringAttribute("category", e.category.isEmpty() ? juce::String("YOURS") : e.category.toUpperCase())); p.file = e.file;
            for (int i = 0; i < NPARAM; ++i) p.v[(size_t)i] = juce::jlimit(INFO[i].lo, INFO[i].hi, (float)x->getDoubleAttribute(INFO[i].id, INFO[i].def));
            all.push_back(p);
        }
    programs = std::move(all); program = juce::jlimit(0, (int)programs.size() - 1, program);
}

void MfsProcessor::apply(const Program &p, bool everything)
{
    { const juce::ScopedLock l(nameLock); name = p.name; cat = p.cat; }
    if (juce::isPositiveAndBelow(p.slot, (int)programs.size())) program = p.slot;   /* (UNDO: back to where it was) */
    for (int i = 0; i < NPARAM; ++i) if (isSound(i) || everything) set(i, p.v[(size_t)i]);
    if (!everything) set(hold, 0);                                  /* (no program starts to sound by itself) */
    forgetKeys = true;                                              /* (a lost note-off must not switch MPE on later) */
}

void MfsProcessor::setCurrentProgram(int i)
{
    if (!juce::isPositiveAndBelow(i, (int)programs.size())) return;
    program = i; apply(programs[(size_t)i]); updateHostDisplay(ChangeDetails().withProgramChanged(true));
}

Program MfsProcessor::now() const { Program p; p.name = programName(); p.cat = category(); p.slot = program; for (int i = 0; i < NPARAM; ++i) p.v[(size_t)i] = value(i); return p; }

bool MfsProcessor::edited() const
{
    if (!juce::isPositiveAndBelow(program, (int)programs.size())) return true;
    for (int i = 0; i < NPARAM; ++i) if (isSound(i) && std::fabs(value(i) - programs[(size_t)program].v[(size_t)i]) > 2e-4f * (INFO[i].hi - INFO[i].lo)) return true;
    return false;
}

int MfsProcessor::store(const juce::String &n)
{
    auto p = now(); auto dir = programFolder(); dir.createDirectory();
    juce::XmlElement x("SCHNUPFEN"); x.setAttribute("name", n); x.setAttribute("category", "YOURS");
    for (int i = 0; i < NPARAM; ++i) if (isSound(i)) x.setAttribute(INFO[i].id, (double)p.v[(size_t)i]);
    auto f = dir.getChildFile(juce::File::createLegalFileName(n.isEmpty() ? "Program" : n) + ".schnupfen");
    if (!x.writeTo(f)) return -1;
    { const juce::ScopedLock l(nameLock); name = n; cat = "YOURS"; }
    loadPrograms();
    for (size_t i = 0; i < programs.size(); ++i) if (programs[i].file == f) program = (int)i;
    updateHostDisplay(ChangeDetails().withProgramChanged(true));
    return program;
}

/* --------------------------------------------------------------------- sound --- */
void MfsProcessor::prepareToPlay(double sr, int n)
{
    engine.prepare(sr, n); for (int i = 0; i < NPARAM; ++i) engine.set(i, value(i)); engine.reset();
    for (int &c : mpeHeld) c = 0;
}

void MfsProcessor::midi(const juce::MidiMessage &m)
{
    if (midiLearn.handle(m, *this, mpeOn && m.getChannel() >= 2)) return;
    const int ch = m.getChannel();
    if (ch >= 1 && ch <= 16) {                                      /* MPE switches itself on: its own message, or notes held on two member channels */
        if (m.isController()) {
            const int c = m.getControllerNumber(), v = m.getControllerValue();
            if (c == 101) rpn[ch][0] = v; else if (c == 100) rpn[ch][1] = v; else if (c == 6 && ch == 1 && rpn[1][0] == 0 && rpn[1][1] == 6) mpeOn = v > 0;
        } else if (ch >= 2 && m.isNoteOn()) { for (int c = 2; c <= 16; ++c) if (c != ch && mpeHeld[c] > 0) mpeOn = true; ++mpeHeld[ch]; }
        else if (ch >= 2 && m.isNoteOff() && mpeHeld[ch] > 0) --mpeHeld[ch];
    }
    if (m.isAllNotesOff() || m.isAllSoundOff()) for (int &k : mpeHeld) k = 0;
    if (mpeOn != mpeWas) { mpeWas = mpeOn; engine.allOff(); engine.mpe(mpeWas); }
    const int c = mpeWas && ch >= 2 ? ch - 1 : 0;                   /* (0: a channel of its own for everything that isn't MPE) */
    if (m.isNoteOn()) engine.noteOn(m.getNoteNumber(), m.getFloatVelocity(), c);
    else if (m.isNoteOff()) engine.noteOff(m.getNoteNumber(), c);
    else if (m.isPitchWheel()) engine.bend((float)(m.getPitchWheelValue() - 8192) / 8192.0f, c);
    else if (m.isChannelPressure()) engine.pressure((float)m.getChannelPressureValue() / 127.0f, c);
    else if (m.isAftertouch()) engine.pressure((float)m.getAfterTouchValue() / 127.0f, c);
    else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allOff();    /* (hosts send both at a stop and at a loop's end: the echoes ring out) */
    else if (m.isController()) {
        const float v = (float)m.getControllerValue() / 127.0f;
        switch (m.getControllerNumber()) {
        case 1: engine.wheel(v); break;
        case 64: engine.pedal(v >= .5f); break;
        case 74: engine.slide(c ? mpeSlide.map(v) : v, c); break;   /* (moves the cutoff round where the knob stands; MPE: up from it, as some controllers rest at 0) */
        case 121: engine.bend(0, c); engine.pressure(0, c); engine.slide(.5f, c); engine.wheel(0); engine.pedal(false); break;
        default: break; }
    }
}

void MfsProcessor::processBlock(juce::AudioBuffer<float> &b, juce::MidiBuffer &mid)
{
    juce::ScopedNoDenormals nd;
    const int n = b.getNumSamples();
    for (int i = 0; i < NPARAM; ++i) engine.set(i, value(i));
    if (doPanic.exchange(false)) engine.panic();
    if (forgetKeys.exchange(false)) for (int &c : mpeHeld) c = 0;
    double bpm = 0, ppq = -1;
    if (auto *ph = getPlayHead()) if (auto pos = ph->getPosition()) {
        if (auto t = pos->getBpm()) bpm = *t;
        if (auto q = pos->getPpqPosition(); q && pos->getIsPlaying()) ppq = *q;
    }
    if (wrapperType == wrapperType_Standalone) { bpm = 0; ppq = -1; }
    hostBpm = (float)bpm; if (bpm <= 0) bpm = value(tempo);
    for (int c = 0; c < b.getNumChannels(); ++c) b.clear(c, 0, n);
    if (b.getNumChannels() < 2) return;
    float *L = b.getWritePointer(0), *R = b.getWritePointer(1); int at = 0;
    auto run = [&](int to) { if (to > at) { engine.process(L + at, R + at, to - at, bpm, ppq < 0 ? -1 : ppq + at * bpm / (60 * getSampleRate())); at = to; } };
    for (const auto meta : mid) { run(juce::jlimit(0, n, meta.samplePosition)); midi(meta.getMessage()); }
    run(n);
    float pk = level.load() * std::exp(-(float)n / (.12f * (float)getSampleRate())); pk = juce::jmax(pk, b.getMagnitude(0, n)); level = pk < 1e-5f ? 0 : pk;
    voices = engine.active(); beat = engine.arpBeat; for (int i = 0; i < 3; ++i) lfo[i] = engine.lfoOut[i];
}

/* --------------------------------------------------------------------- state --- */
void MfsProcessor::getStateInformation(juce::MemoryBlock &d)
{
    auto s = apvts.copyState();
    s.setProperty("name", programName(), nullptr); s.setProperty("category", category(), nullptr); s.setProperty("program", program, nullptr);
    s.setProperty("uiScale", uiScale.load(), nullptr); s.setProperty("uiScaleSet", uiScaleSet.load(), nullptr); s.setProperty("mpe", mpeOn.load(), nullptr);
    for (int i = 0; i < NUI; ++i) s.setProperty("ui" + juce::String(i), ui[i].load(), nullptr);
    mpeSlide.save(s); midiLearn.save(s, *this);
    if (auto x = s.createXml()) copyXmlToBinary(*x, d);
}

void MfsProcessor::setStateInformation(const void *data, int size)
{
    auto x = getXmlFromBinary(data, size);
    if (!x || !x->hasTagName(apvts.state.getType())) return;
    auto s = juce::ValueTree::fromXml(*x); apvts.replaceState(s);
    { const juce::ScopedLock l(nameLock); name = s.getProperty("name", "INIT").toString(); cat = s.getProperty("category", "").toString(); }
    program = juce::jlimit(0, juce::jmax(0, (int)programs.size() - 1), (int)s.getProperty("program", 0));
    for (size_t i = 0; i < programs.size(); ++i) if (programs[i].name == name) { program = (int)i; break; }   /* (the list may have grown since) */
    if (s.hasProperty("uiScale")) { uiScale = (float)s.getProperty("uiScale"); uiScaleSet = (bool)s.getProperty("uiScaleSet", true); }
    mpeOn = (bool)s.getProperty("mpe", false);
    for (int i = 0; i < NUI; ++i) ui[i] = juce::jlimit(0, 64, (int)s.getProperty("ui" + juce::String(i), 0));
    mpeSlide.load(s); midiLearn.load(s, *this);
}

juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new MfsProcessor(); }

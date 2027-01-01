/* SPDX-License-Identifier: MPL-2.0
 * MÄNNERSCHNUPFEN as a plugin (VST3, AU, LV2) and an app: the engine (dsp/Engine.h), its parameters for the host, the programs, MIDI and MPE. */
#pragma once
#include <array>
#include <atomic>
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"
#include "Presets.h"
#include "SwtdMidiLearn.h"
#include "SwtdSlide.h"
#define MFS_NAME "MAENNERSCHNUPFEN"

struct Program { juce::String name, cat; std::array<float, mfs::NPARAM> v{}; juce::File file; int slot = -1; };

class MfsProcessor : public juce::AudioProcessor, public swtd::MidiLearnHost
{
public:
    MfsProcessor();
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout &l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;
    using juce::AudioProcessor::processBlock;
    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return MFS_NAME; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 12.0; }
    static constexpr int HOST_PROGRAMS = 1024;                      /* (VST3 hosts size the list once) */
    int getNumPrograms() override { return wrapperType == wrapperType_VST3 ? juce::jmax(HOST_PROGRAMS, (int)programs.size()) : (int)programs.size(); }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int i) override { return juce::isPositiveAndBelow(i, (int)programs.size()) ? programs[(size_t)i].name : juce::String(); }
    void changeProgramName(int, const juce::String &) override {}
    void getStateInformation(juce::MemoryBlock &) override;
    void setStateInformation(const void *, int) override;

    swtd::MidiLearn midiLearn;
    swtd::MidiLearn &getMidiLearn() override { return midiLearn; }
    juce::AudioProcessorValueTreeState apvts;
    juce::RangedAudioParameter *param(int i) const { return prm[i]; }
    float value(int i) const { return raw[i]->load(std::memory_order_relaxed); }
    void set(int i, float v);                                       /* (one gesture) */

    /* programs: INIT and the three SIGNATURE sounds, then the player's own (Documents/swtdr34mz/MAENNERSCHNUPFEN/Programs) */
    std::vector<Program> programs;
    static juce::File programFolder();
    void loadPrograms();
    int store(const juce::String &name);
    void apply(const Program &, bool everything = false);           /* (everything: UNDO, with HOLD and the voice limit) */
    Program now() const;                                            /* what sounds at the moment */
    bool edited() const;
    juce::String programName() const { const juce::ScopedLock l(nameLock); return name; }
    juce::String category() const { const juce::ScopedLock l(nameLock); return cat; }
    void panic() { doPanic = true; }

    /* what the panel shows */
    std::atomic<int> voices{0}; std::atomic<float> level{0}, lfo[3] = {}, hostBpm{0}; std::atomic<bool> beat{false}, mpeOn{false};
    swtd::MpeSlide mpeSlide;                                        /* (CC 74 of an MPE note: up from the knob, unless told otherwise) */
    enum Ui { U_OSC, U_LFO, U_T1, U_T2, U_SLOT, U_TARGET, U_FXA, U_FXB, U_FILT, U_MENU, U_PAGE, U_VIEW, NUI };
    std::atomic<int> ui[NUI] = {};                                  /* (what is selected on it; kept with the project) */
    std::atomic<float> uiScale{0}; std::atomic<bool> uiScaleSet{false};

private:
    mfs::Engine engine;
    juce::RangedAudioParameter *prm[mfs::NPARAM] = {};
    std::atomic<float> *raw[mfs::NPARAM] = {};
    int program = 0;
    juce::String name{"INIT"}, cat{"INIT"};
    juce::CriticalSection nameLock;
    std::atomic<bool> doPanic{false}, forgetKeys{false};
    int mpeHeld[17] = {}, rpn[17][2] = {};
    bool mpeWas = false;
    void midi(const juce::MidiMessage &);
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MfsProcessor)
};

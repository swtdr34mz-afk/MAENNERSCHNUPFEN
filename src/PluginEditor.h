/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
#include "Panel.h"
#include "ManualText.h"
#include "TipsText.h"
#include "WindowSize.h"
#include "SwtdWelcome.h"

class MfsEditor : public juce::AudioProcessorEditor
{
public:
    explicit MfsEditor(MfsProcessor &);
    void resized() override;
    MfsPanel &getPanel() { return panel; }
    szoom::Driver &getZoom() { return zoom; }
private:
    void placeHelp();
    MfsProcessor &proc; bool sized = false;
    juce::SharedResourcePointer<art::Set> pictures;                  /* (before the panel: freed after it) */
    MfsPanel panel;
    szoom::Driver zoom{*this, panel, (float)PANEL_W, (float)PANEL_H, art::RED, art::RED, &panel.sharp};
    swtd::Tips tips{this, "maennerschnupfen", kTips};
    swtd::ValueEntry values{this, tips};
    swtd::HelpButton help{"maennerschnupfen"};
    std::unique_ptr<welcome::Card> card;
    swtd::SoftWindow softWindow{*this};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MfsEditor)
};

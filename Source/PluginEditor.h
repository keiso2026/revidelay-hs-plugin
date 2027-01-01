#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

// Mode menu trigger - a plain juce::Button, NOT a ComboBox.
// Why: re-selecting the currently shown mode must re-apply
// its preset (that is how the user clears the " *"), but a
// stock ComboBox never fires onChange for an unchanged id
// (setSelectedId suppresses the notification). Do NOT work
// around that by overriding ComboBox::showPopup(): every
// route to a ComboBox menu funnels through
// ComboBox::showPopupIfNotActive(), which latches the private
// menuActive flag and only calls showPopup() while it is
// false; only the STOCK showPopup clears the latch, so an
// override leaves menuActive true forever and the menu opens
// exactly once (ReviDrum V v1.2.1 bug, corrected in v1.2.2).
// This trigger carries NO popup state - every click fires
// onClick, the editor shows its own PopupMenu (which reports
// EVERY chosen id, including the current mode, and 0 on
// dismiss), and the processor half (requestModeReapply())
// makes the re-apply land. Keep the two halves together, and
// do not "simplify" this back into a ComboBox. (Template
// pattern: PresetMenuButton in ~/workspace/vst-template.)
class ModeMenuButton final : public juce::Button
{
public:
    ModeMenuButton() : juce::Button ({}) {}
    void setDisplayedText (const juce::String& text) { displayedText = text; repaint(); }
    juce::String getDisplayedText() const { return displayedText; }
    void paintButton (juce::Graphics& g, bool highlighted, bool down) override
    {
        auto bounds = getLocalBounds().toFloat();
        g.setColour (juce::Colour (0xff2f3b46));
        g.fillRoundedRectangle (bounds, 3.0f);
        g.setColour (juce::Colour (0xff9aa4ac));
        g.drawRoundedRectangle (bounds.reduced (0.5f), 3.0f, 1.0f);
        const float arrowW = 26.0f;
        g.setColour (highlighted || down ? juce::Colour (0xff4da3ff) : juce::Colour (0xff8e8e96));
        juce::Path arrow;
        const float cx = bounds.getRight() - arrowW * 0.5f, cy = bounds.getCentreY();
        arrow.addTriangle (cx - 5.0f, cy - 3.0f, cx + 5.0f, cy - 3.0f, cx, cy + 4.0f);
        g.fillPath (arrow);
        g.setColour (juce::Colours::whitesmoke);
        g.setFont (juce::FontOptions (13.5f));
        g.drawText (displayedText, getLocalBounds().withWidth ((int) (bounds.getWidth() - arrowW - 4)).reduced (8, 0),
                    juce::Justification::centredLeft, true);
    }
private:
    juce::String displayedText;
};

class SimpleHaasAudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit SimpleHaasAudioProcessorEditor (SimpleHaasAudioProcessor& processor);
    ~SimpleHaasAudioProcessorEditor() override;
    void paint (juce::Graphics& g) override;
    void resized() override;
    // The mode menu path: the trigger button's onClick calls
    // openModeMenu() and nothing else (no latched state, so it
    // works on every click); the async result lands in
    // handleModeMenuResult() (0 = dismissed, change nothing).
    // Public, with a presenter test hook, so the headless
    // tests can verify the menu opens repeatedly and that
    // re-selecting the current mode re-applies its preset.
    void openModeMenu();
    void handleModeMenuResult (int result);
    // Applies one mode-menu choice (item id = mode index + 1).
    // Called by the popup-result handler; public so the test
    // harness can drive the exact menu path headlessly.
    void applyModeMenuChoice (int itemId);
    // Refreshes the mode trigger text, including the
    // "modified" asterisk: while delay / side / delayLevel
    // differ from the selected mode's preset, the name is
    // shown with " *" appended. Called by the editor timer
    // (so knob edits and host automation track) and public so
    // the headless tests can drive the exact display path.
    void refreshModeDisplay();
    juce::String getModeDisplayText() const { return modeBox.getDisplayedText(); }
    int getModeMenuOpenCount() const noexcept { return modeMenuOpenCount; }
    using ModeMenuPresenter = std::function<void (juce::PopupMenu, std::function<void (int)>)>;
    void setModeMenuPresenter (ModeMenuPresenter presenter) { modeMenuPresenter = std::move (presenter); }
private:
    void timerCallback() override;
    void setupRotarySlider (juce::Slider& slider, juce::Label& label, const juce::String& name);
    int currentModeIndex() const;
    SimpleHaasAudioProcessor& audioProcessor;
    juce::Label titleLabel, modeLabel, sideLabel, versionLabel;
    ModeMenuButton modeBox;
    juce::ComboBox sideBox;
    juce::StringArray modeNames; // read from the mode parameter
    int modeMenuOpenCount = 0;
    ModeMenuPresenter modeMenuPresenter;
    juce::ToggleButton powerToggle { "ON" };
    juce::ToggleButton monoCheckToggle { "Mono Check" };
    struct SliderWithLabel { juce::Slider slider; juce::Label label; };
    SliderWithLabel delaySlider, delayLevelSlider, outputSlider;
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<SliderAttachment> delayAttachment, delayLevelAttachment, outputAttachment;
    std::unique_ptr<ComboBoxAttachment> sideAttachment;
    std::unique_ptr<ButtonAttachment> monoCheckAttachment;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SimpleHaasAudioProcessorEditor)
};

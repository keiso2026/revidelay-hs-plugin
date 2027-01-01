#include "PluginProcessor.h"
#include "PluginEditor.h"

SimpleHaasAudioProcessorEditor::SimpleHaasAudioProcessorEditor (SimpleHaasAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    auto& apvts = audioProcessor.getValueTreeState();
    titleLabel.setText ("ReviDelay HS", juce::dontSendNotification);
    titleLabel.setFont (juce::FontOptions (20.0f, juce::Font::bold));
    titleLabel.setColour (juce::Label::textColourId, juce::Colours::whitesmoke);
    titleLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (titleLabel);

    modeLabel.setText ("Mode", juce::dontSendNotification);
    modeLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    modeLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (modeLabel);
    // Mode names come from the mode parameter itself, so the
    // menu can never drift from the processor's list.
    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (
            apvts.getParameter (SimpleHaasAudioProcessor::modeParameterID)))
        modeNames = choice->choices;
    addAndMakeVisible (modeBox);
    // The mode trigger is a plain button (see ModeMenuButton
    // in the header): onClick -> openModeMenu(), no latched
    // popup state anywhere, so the menu opens on every click
    // and re-selecting the current mode is reported.
    modeBox.onClick = [this] { openModeMenu(); };
    refreshModeDisplay();

    sideLabel.setText ("Side", juce::dontSendNotification);
    sideLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    sideLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (sideLabel);
    sideBox.addItem ("L Delay", 1); sideBox.addItem ("R Delay", 2);
    addAndMakeVisible (sideBox);
    sideAttachment = std::make_unique<ComboBoxAttachment> (apvts, SimpleHaasAudioProcessor::sideParameterID, sideBox);

    powerToggle.setColour (juce::ToggleButton::textColourId, juce::Colours::whitesmoke);
    powerToggle.setColour (juce::ToggleButton::tickColourId, juce::Colour (0xff4da3ff));
    const bool effectOn = apvts.getRawParameterValue (SimpleHaasAudioProcessor::bypassParameterID)->load() < 0.5f;
    powerToggle.setToggleState (effectOn, juce::dontSendNotification);
    powerToggle.onClick = [this]
    {
        const bool on = powerToggle.getToggleState();
        if (auto* param = audioProcessor.getValueTreeState().getParameter (SimpleHaasAudioProcessor::bypassParameterID))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (param->convertTo0to1 (on ? 0.0f : 1.0f));
            param->endChangeGesture();
        }
    };
    addAndMakeVisible (powerToggle);

    monoCheckToggle.setColour (juce::ToggleButton::textColourId, juce::Colours::whitesmoke);
    monoCheckToggle.setColour (juce::ToggleButton::tickColourId, juce::Colour (0xffffa94d));
    addAndMakeVisible (monoCheckToggle);
    monoCheckAttachment = std::make_unique<ButtonAttachment> (apvts, SimpleHaasAudioProcessor::monoCheckParameterID, monoCheckToggle);

    setupRotarySlider (delaySlider.slider, delaySlider.label, "Delay");
    setupRotarySlider (delayLevelSlider.slider, delayLevelSlider.label, "Delay Level");
    setupRotarySlider (outputSlider.slider, outputSlider.label, "Output");
    delayAttachment = std::make_unique<SliderAttachment> (apvts, SimpleHaasAudioProcessor::delayParameterID, delaySlider.slider);
    delayLevelAttachment = std::make_unique<SliderAttachment> (apvts, SimpleHaasAudioProcessor::delayLevelParameterID, delayLevelSlider.slider);
    outputAttachment = std::make_unique<SliderAttachment> (apvts, SimpleHaasAudioProcessor::outputParameterID, outputSlider.slider);

    // Version from the project definition (CMake project VERSION via ProjectInfo), never hard-coded separately.
    versionLabel.setText ("v" + juce::String (ProjectInfo::versionString), juce::dontSendNotification);
    versionLabel.setFont (juce::FontOptions (11.0f));
    versionLabel.setJustificationType (juce::Justification::bottomRight);
    versionLabel.setColour (juce::Label::textColourId, juce::Colours::grey);
    addAndMakeVisible (versionLabel);

    setSize (520, 360);
    startTimerHz (10);
}
SimpleHaasAudioProcessorEditor::~SimpleHaasAudioProcessorEditor() { stopTimer(); }

void SimpleHaasAudioProcessorEditor::setupRotarySlider (juce::Slider& slider, juce::Label& label, const juce::String& name)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 18);
    slider.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xff4da3ff));
    slider.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff3a3a3a));
    slider.setColour (juce::Slider::thumbColourId, juce::Colours::whitesmoke);
    slider.setColour (juce::Slider::textBoxTextColourId, juce::Colours::lightgrey);
    addAndMakeVisible (slider);
    label.setText (name, juce::dontSendNotification);
    label.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    label.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (label);
}
void SimpleHaasAudioProcessorEditor::timerCallback()
{
    const bool effectOn = audioProcessor.getValueTreeState()
        .getRawParameterValue (SimpleHaasAudioProcessor::bypassParameterID)->load() < 0.5f;
    if (powerToggle.getToggleState() != effectOn)
        powerToggle.setToggleState (effectOn, juce::dontSendNotification);
    // Always refresh: the modified asterisk must track knob
    // edits and host automation (the refresh only repaints on
    // change).
    refreshModeDisplay();
}
int SimpleHaasAudioProcessorEditor::currentModeIndex() const
{
    const int index = (int) audioProcessor.getValueTreeState()
        .getRawParameterValue (SimpleHaasAudioProcessor::modeParameterID)->load();
    return juce::jlimit (0, juce::jmax (0, modeNames.size() - 1), index);
}
void SimpleHaasAudioProcessorEditor::refreshModeDisplay()
{
    juce::String text;
    if (! modeNames.isEmpty())
        text = modeNames[currentModeIndex()];
    // Modified asterisk: while delay / side / delayLevel
    // differ from the selected mode's preset, append " *".
    // Returning those values to the preset removes it again;
    // Output / Mono Check / ON never add it (the processor's
    // comparison only covers the three preset parameters).
    if (text.isNotEmpty() && audioProcessor.currentModeSettingsModified())
        text += " *";
    if (modeBox.getDisplayedText() != text)
        modeBox.setDisplayedText (text);
}
void SimpleHaasAudioProcessorEditor::openModeMenu()
{
    // The editor's own mode menu, with the current mode
    // ticked and plain names (no asterisk in the menu). A
    // PopupMenu reports every chosen id - including the
    // current mode - and reports 0 when dismissed, so
    // re-selecting re-applies and cancelling changes nothing.
    // Reached from a plain button click with no ComboBox
    // menuActive latch in between (see the header), so it runs
    // on every click, indefinitely.
    juce::PopupMenu menu;
    const int current = currentModeIndex();
    for (int i = 0; i < modeNames.size(); ++i)
        menu.addItem (i + 1, modeNames[i], true, i == current);
    ++modeMenuOpenCount;
    juce::Component::SafePointer<SimpleHaasAudioProcessorEditor> safeThis (this);
    auto callback = [safeThis] (int result)
    {
        if (auto* self = safeThis.getComponent())
            self->handleModeMenuResult (result);
    };
    if (modeMenuPresenter != nullptr)
        modeMenuPresenter (menu, callback);   // test hook only
    else
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&modeBox), callback);
}
void SimpleHaasAudioProcessorEditor::handleModeMenuResult (int result)
{
    if (result == 0) return;   // dismissed: change nothing
    applyModeMenuChoice (result);
    refreshModeDisplay();
}
void SimpleHaasAudioProcessorEditor::applyModeMenuChoice (int itemId)
{
    if (itemId < 1 || itemId > modeNames.size()) return;
    if (auto* param = audioProcessor.getValueTreeState().getParameter (
            SimpleHaasAudioProcessor::modeParameterID))
    {
        param->beginChangeGesture();
        param->setValueNotifyingHost (param->convertTo0to1 ((float) (itemId - 1)));
        param->endChangeGesture();
        // The requestModeReapply() call matters: if this mode
        // was already current, setting the parameter changed
        // nothing, so the processor's change poll would never
        // re-apply it. When the value DID change, the request
        // is harmless - the poll applies the preset exactly
        // once either way.
        audioProcessor.requestModeReapply (itemId - 1);
    }
}
void SimpleHaasAudioProcessorEditor::paint (juce::Graphics& g) { g.fillAll (juce::Colour (0xff202024)); }
void SimpleHaasAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (16);
    titleLabel.setBounds (area.removeFromTop (32));
    area.removeFromTop (8);
    auto topRow = area.removeFromTop (30);
    powerToggle.setBounds (topRow.removeFromRight (80));
    monoCheckToggle.setBounds (topRow.removeFromRight (120));
    modeLabel.setBounds (topRow.removeFromLeft (44));
    topRow.removeFromLeft (6);
    modeBox.setBounds (topRow.removeFromLeft (140));
    area.removeFromTop (10);
    auto sideRow = area.removeFromTop (30);
    sideLabel.setBounds (sideRow.removeFromLeft (44));
    sideRow.removeFromLeft (6);
    sideBox.setBounds (sideRow.removeFromLeft (140));
    area.removeFromTop (16);
    const int columnWidth = area.getWidth() / 3;
    for (auto* item : { &delaySlider, &delayLevelSlider, &outputSlider })
    {
        auto column = area.removeFromLeft (columnWidth);
        item->label.setBounds (column.removeFromTop (22));
        column.removeFromTop (4);
        item->slider.setBounds (column.removeFromTop (150));
    }
    versionLabel.setBounds (getLocalBounds().reduced (8).removeFromBottom (18).removeFromRight (70));
}

#pragma once
#include <JuceHeader.h>

// ReviDelay HS (formerly Simple Haas) - Haas effect (precedence effect) widener.
// One channel is delayed by 0..40 ms; the earlier channel is perceived
// as the source position and the delayed one as width/reflection.
// Parameters (APVTS):
//  bypass     bool, false=ON. ~40 ms crossfade, DSP always runs.
//  delay      0..40 ms, default 13, step 0.01. Smoothed + Lagrange3
//             interpolated delay line to avoid zipper/pitch artefacts.
//  side       choice L Delay / R Delay, default R Delay.
//  delayLevel -60..0 dB, default 0. Level of the delayed channel.
//  output     -24..+12 dB, default 0.
//  mode       choice Subtle/Vocal Wide/Guitar Wide/Extreme. Changing
//             it sets delay/side/delayLevel presets (lastMode pattern,
//             never on state load). Default Vocal Wide. While delay/
//             side/delayLevel differ from the selected mode's preset,
//             the editor shows the mode name with " *" appended;
//             re-selecting the same mode re-applies its preset
//             (requestModeReapply()).
//  monoCheck  bool, default false. ON: (L+R)*0.5 to both channels,
//             ~30 ms crossfade. Not part of mode presets, and
//             changing it (or output / bypass) never adds the " *".
class SimpleHaasAudioProcessor final : public juce::AudioProcessor
{
public:
    SimpleHaasAudioProcessor();
    ~SimpleHaasAudioProcessor() override;
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.040; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;
    juce::AudioProcessorValueTreeState& getValueTreeState() { return apvts; }
    // GUI mode-menu re-selection: choosing the mode that is
    // ALREADY current changes no parameter value, so the
    // processBlock change poll (applyModePresetIfChanged) would
    // never re-apply it. The editor calls this right after
    // setting the mode parameter from its menu; the next
    // processBlock then applies that mode's preset once more
    // (this is how the user clears the " *" by re-selecting).
    // Template pattern (PresetMenuButton + requestPresetReapply);
    // keep the two halves together.
    void requestModeReapply (int index) { pendingModeReapply.store (index); }
    // Preset-modified indicator: true while delay / side /
    // delayLevel differ from the selected mode's preset values
    // (compared in normalised 0..1 space, tolerance 1e-4, from
    // the same shared preset table that applying a mode uses).
    // Output, Mono Check and Bypass are outside the presets and
    // are never compared. Message-thread / editor use only -
    // never call from the audio thread.
    bool currentModeSettingsModified() const;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    static constexpr const char* bypassParameterID     = "bypass";
    static constexpr const char* delayParameterID      = "delay";
    static constexpr const char* sideParameterID       = "side";
    static constexpr const char* delayLevelParameterID = "delayLevel";
    static constexpr const char* outputParameterID     = "output";
    static constexpr const char* modeParameterID       = "mode";
    static constexpr const char* monoCheckParameterID  = "monoCheck";
private:
    // One shared mode-preset table: applying a mode and the
    // " *" comparison both read it, so they cannot drift.
    // Order matches the mode parameter's choices.
    struct ModePreset { float delayMs; int side; float delayLevelDb; }; // side: 0 = L Delay, 1 = R Delay
    static const ModePreset& modePreset (int index);
    void applyModePresetIfChanged();
    void setParameterValue (const char* parameterID, float plainValue);
    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float>* bypassParameter = nullptr;
    std::atomic<float>* delayParameter = nullptr;
    std::atomic<float>* sideParameter = nullptr;
    std::atomic<float>* delayLevelParameter = nullptr;
    std::atomic<float>* outputParameter = nullptr;
    std::atomic<float>* modeParameter = nullptr;
    std::atomic<float>* monoCheckParameter = nullptr;
    int lastMode = -1;
    std::atomic<int> pendingModeReapply { -1 };
    using DelayLineType = juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd>;
    DelayLineType delayLineL, delayLineR;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedDelayMs, smoothedDelayLevelGain, smoothedOutputGain, smoothedBypassGain, smoothedMonoGain;
    double currentSampleRate = 44100.0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SimpleHaasAudioProcessor)
};

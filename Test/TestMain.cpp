// Headless editor-sequence tests for the preset-modified " *"
// (ReviDelay HS v1.1.0). Build with -DSIMPLEHAAS_BUILD_TESTS=ON
// and run the produced console app; exit code 0 = all passed.
//
// These drive the editor/trigger path (openModeMenu via the
// presenter test hook -> menu callback -> applyModeMenuChoice
// -> requestModeReapply -> processBlock), not just processor
// calls, because menu latching and same-item suppression live
// in those transitions (standing rule in the build skill).
#include <JuceHeader.h>
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"

namespace
{
int failures = 0;
int checks = 0;

void check (bool condition, const char* what)
{
    ++checks;
    std::printf ("[%s] %s\n", condition ? "PASS" : "FAIL", what);
    if (! condition) ++failures;
}

void setPlain (SimpleHaasAudioProcessor& proc, const char* id, float plainValue)
{
    auto* param = proc.getValueTreeState().getParameter (id);
    jassert (param != nullptr);
    param->beginChangeGesture();
    param->setValueNotifyingHost (param->convertTo0to1 (plainValue));
    param->endChangeGesture();
}

float getPlain (SimpleHaasAudioProcessor& proc, const char* id)
{
    return proc.getValueTreeState().getRawParameterValue (id)->load();
}

void runBlock (SimpleHaasAudioProcessor& proc)
{
    juce::AudioBuffer<float> buffer (2, 512);
    buffer.clear();
    juce::MidiBuffer midi;
    proc.processBlock (buffer, midi);
}

// Captures the menu the editor presents, so a test can inspect
// it and answer it exactly as a user click would.
struct MenuCapture
{
    juce::PopupMenu menu;
    std::function<void (int)> callback;
    bool presented = false;

    void install (SimpleHaasAudioProcessorEditor& editor)
    {
        editor.setModeMenuPresenter ([this] (juce::PopupMenu m, std::function<void (int)> cb)
        {
            menu = m;
            callback = std::move (cb);
            presented = true;
        });
    }

    void choose (int itemId)
    {
        jassert (presented && callback != nullptr);
        auto cb = callback;
        presented = false;
        callback = nullptr;
        cb (itemId);
    }

    bool itemTicked (int itemId) const
    {
        for (juce::PopupMenu::MenuItemIterator it (menu); it.next();)
            if (it.getItem().itemID == itemId)
                return it.getItem().isTicked;
        return false;
    }

    juce::String itemText (int itemId) const
    {
        for (juce::PopupMenu::MenuItemIterator it (menu); it.next();)
            if (it.getItem().itemID == itemId)
                return it.getItem().text;
        return {};
    }
};
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI init;

    SimpleHaasAudioProcessor proc;
    proc.prepareToPlay (48000.0, 512);
    runBlock (proc); // first block records the mode (no preset overwrite)
    std::unique_ptr<SimpleHaasAudioProcessorEditor> editor (
        dynamic_cast<SimpleHaasAudioProcessorEditor*> (proc.createEditor()));
    check (editor != nullptr, "editor created");
    if (editor == nullptr) return 1;
    editor->setVisible (true);

    MenuCapture menu;
    menu.install (*editor);

    // Shipped defaults: Mode = Vocal Wide and Delay default is
    // 13 ms, matching the Vocal Wide preset, so a fresh
    // instance shows no asterisk.
    editor->refreshModeDisplay();
    check (std::abs (getPlain (proc, "delay") - 13.0f) < 0.001f,
           "fresh instance Delay default is 13 ms");
    check (! proc.currentModeSettingsModified(),
           "fresh instance is not modified (defaults match Vocal Wide)");
    check (editor->getModeDisplayText() == "Vocal Wide",
           "fresh instance shows \"Vocal Wide\" without asterisk");

    // (a) Select Vocal Wide from the menu -> preset applied,
    // asterisk cleared. Edit Delay -> asterisk. Re-select the
    // SAME mode -> preset restored, asterisk cleared.
    editor->openModeMenu();
    check (menu.presented, "(a) mode menu presented on first open");
    check (menu.itemTicked (2), "(a) current mode (Vocal Wide) ticked in menu");
    check (menu.itemText (2) == "Vocal Wide", "(a) menu item text has no asterisk");
    menu.choose (2); // Vocal Wide (already current: re-apply path)
    runBlock (proc);
    editor->refreshModeDisplay();
    check (std::abs (getPlain (proc, "delay") - 13.0f) < 0.001f,
           "(a) selecting Vocal Wide applied Delay 13 ms");
    check (! proc.currentModeSettingsModified(), "(a) not modified after preset applied");
    check (editor->getModeDisplayText() == "Vocal Wide",
           "(a) display \"Vocal Wide\" without asterisk");

    setPlain (proc, "delay", 15.0f);
    editor->refreshModeDisplay();
    check (proc.currentModeSettingsModified(), "(a) editing Delay marks modified");
    check (editor->getModeDisplayText() == "Vocal Wide *",
           "(a) display \"Vocal Wide *\" after Delay edit");

    editor->openModeMenu();
    menu.choose (2); // re-select the same mode
    runBlock (proc);
    editor->refreshModeDisplay();
    check (std::abs (getPlain (proc, "delay") - 13.0f) < 0.001f,
           "(a) re-selecting same mode restored Delay 13 ms");
    check (editor->getModeDisplayText() == "Vocal Wide",
           "(a) asterisk cleared after re-select");

    // (b) Output / Mono Check / ON are outside the presets:
    // changing them alone must not add the asterisk.
    setPlain (proc, "output", -6.0f);
    setPlain (proc, "monoCheck", 1.0f);
    setPlain (proc, "bypass", 1.0f);
    editor->refreshModeDisplay();
    check (! proc.currentModeSettingsModified(),
           "(b) Output + Mono Check + ON edits do not mark modified");
    check (editor->getModeDisplayText() == "Vocal Wide",
           "(b) no asterisk after Output/Mono Check/ON edits");
    setPlain (proc, "output", 0.0f);
    setPlain (proc, "monoCheck", 0.0f);
    setPlain (proc, "bypass", 0.0f);

    // (c) Side and Delay Level edits each mark modified;
    // returning them to the preset values clears it.
    setPlain (proc, "side", 0.0f); // L Delay (preset: R)
    editor->refreshModeDisplay();
    check (proc.currentModeSettingsModified(), "(c) editing Side marks modified");
    check (editor->getModeDisplayText() == "Vocal Wide *",
           "(c) asterisk after Side edit");
    setPlain (proc, "side", 1.0f);
    editor->refreshModeDisplay();
    check (! proc.currentModeSettingsModified(),
           "(c) returning Side to preset clears modified");

    setPlain (proc, "delayLevel", -3.0f);
    editor->refreshModeDisplay();
    check (proc.currentModeSettingsModified(), "(c) editing Delay Level marks modified");
    setPlain (proc, "delayLevel", 0.0f);
    editor->refreshModeDisplay();
    check (! proc.currentModeSettingsModified(),
           "(c) returning Delay Level to preset clears modified");

    // (d) Menu opens repeatedly (not latched): dismiss changes
    // nothing, then a later open + select still works.
    const int opensBefore = editor->getModeMenuOpenCount();
    editor->openModeMenu();
    check (menu.presented, "(d) menu presented again after previous selections");
    menu.choose (0); // dismissed
    runBlock (proc);
    editor->refreshModeDisplay();
    check (std::abs (getPlain (proc, "delay") - 13.0f) < 0.001f
               && editor->getModeDisplayText() == "Vocal Wide",
           "(d) dismissing the menu changed nothing");

    editor->openModeMenu();
    check (menu.presented, "(d) menu presented after a dismiss (not latched)");
    menu.choose (1); // Subtle
    runBlock (proc);
    editor->refreshModeDisplay();
    check (std::abs (getPlain (proc, "delay") - 8.0f) < 0.001f
               && std::abs (getPlain (proc, "delayLevel") - (-3.0f)) < 0.001f,
           "(d) selecting Subtle applied Delay 8 ms / Delay Level -3 dB");
    check (editor->getModeDisplayText() == "Subtle",
           "(d) display \"Subtle\" without asterisk");
    check (editor->getModeMenuOpenCount() == opensBefore + 2,
           "(d) menu open count advanced on every open");

    editor->openModeMenu();
    menu.choose (2); // back to Vocal Wide
    runBlock (proc);
    editor->refreshModeDisplay();
    check (editor->getModeDisplayText() == "Vocal Wide",
           "(d) switching back to Vocal Wide applied its preset");

    // (e) State save/restore with tweaked values: the restored
    // values are not overwritten by the preset, and the
    // asterisk shows.
    setPlain (proc, "delay", 15.0f);
    juce::MemoryBlock state;
    proc.getStateInformation (state);

    SimpleHaasAudioProcessor proc2;
    proc2.setStateInformation (state.getData(), (int) state.getSize());
    proc2.prepareToPlay (48000.0, 512);
    runBlock (proc2); // must record the mode, not apply the preset
    check (std::abs (getPlain (proc2, "delay") - 15.0f) < 0.001f,
           "(e) restored Delay 15 ms not overwritten by preset");
    check (proc2.currentModeSettingsModified(),
           "(e) restored mismatch reports modified");
    std::unique_ptr<SimpleHaasAudioProcessorEditor> editor2 (
        dynamic_cast<SimpleHaasAudioProcessorEditor*> (proc2.createEditor()));
    check (editor2 != nullptr, "(e) editor created for restored state");
    if (editor2 != nullptr)
    {
        editor2->setVisible (true);
        editor2->refreshModeDisplay();
        check (editor2->getModeDisplayText() == "Vocal Wide *",
               "(e) restored state displays \"Vocal Wide *\"");
    }

    std::printf ("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}

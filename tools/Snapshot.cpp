// Renders the editor to PNGs (one per theme) for the docs, smoke-tests the processor
// (presets, state round trip, MIDI in -> sound out), and, if paths
// to built VST3 bundles are given, loads each one like a host would.
#include "../Source/plugin/PluginEditor.h"
#include "Presets.h"

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File outDir (argc > 1 ? juce::String (argv[1]) : juce::File::getCurrentWorkingDirectory().getFullPathName());
    outDir.createDirectory();
    int failures = 0;
    auto check = [&] (bool ok, const juce::String& what) { std::printf ("%s  %s\n", ok ? "ok  " : "FAIL", what.toRawUTF8()); if (! ok) ++failures; };

    ur::UprightRollProcessor proc;
    proc.setPlayConfigDetails (0, 2, 48000.0, 512);
    proc.prepareToPlay (48000.0, 512);
    proc.loadFactoryPreset (4);   // Jazz Step Roller
    check (proc.getPresetName() == "Jazz Step Roller", "factory preset loads");

    // play a short rolling line so the string and the scope show something
    juce::AudioBuffer<float> buf (2, 512);
    double peak = 0;
    const int line[] = { 28, 40, 31, 43 };
    for (int b = 0; b < 60; ++b)
    {
        juce::MidiBuffer midi;
        if (b % 12 == 0) midi.addEvent (juce::MidiMessage::noteOn (1, line[(b / 12) % 4], (juce::uint8) 112), 10);
        if (b % 12 == 8) midi.addEvent (juce::MidiMessage::noteOff (1, line[(b / 12) % 4]), 10);
        if (b == 50) midi.addEvent (juce::MidiMessage::noteOn (1, 33, (juce::uint8) 120), 0);
        buf.clear();
        proc.processBlock (buf, midi);
        peak = juce::jmax (peak, (double) buf.getMagnitude (0, 512));
    }
    check (peak > 0.05, "plays from MIDI (peak " + juce::String (peak, 3) + ")");

    for (int t = 0; t < (int) ur::themes().size(); ++t)
    {
        proc.themeIndex = t;
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        if (auto* e = dynamic_cast<ur::UprightRollEditor*> (ed.get())) { e->setScale (1.0f); e->getContent().refreshNow(); }
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
        auto name = ur::themes()[(size_t) t].name.toLowerCase().replaceCharacter (' ', '-');
        juce::FileOutputStream os (outDir.getChildFile ("theme-" + name + ".png"));
        os.setPosition (0); os.truncate();
        juce::PNGImageFormat().writeImageToStream (img, os);
    }

    // state round trip keeps the parameters and the UI settings
    {
        proc.themeIndex = 2; proc.uiScale = 1.25f;
        if (auto* p = proc.apvts.getParameter ("body")) p->setValueNotifyingHost (0.77f);
        juce::MemoryBlock state;
        proc.getStateInformation (state);
        ur::UprightRollProcessor p2;
        p2.setStateInformation (state.getData(), (int) state.getSize());
        check (p2.themeIndex == 2 && std::abs (p2.uiScale - 1.25f) < 1e-6f, "theme and scale restored");
        check (std::abs (p2.apvts.getParameter ("body")->getValue() - 0.77f) < 1e-4f, "parameters restored");
        check (p2.getPresetName() == proc.getPresetName(), "preset name restored");
    }
    // user preset save / load
    {
        const auto name = juce::String ("zz-snapshot-test-") + juce::String (juce::Time::currentTimeMillis());
        if (auto* p = proc.apvts.getParameter ("ghost")) p->setValueNotifyingHost (0.9f);
        check (proc.saveUserPreset (name), "user preset saves");
        proc.loadFactoryPreset (0);
        const auto f = ur::UprightRollProcessor::userPresetFolder().getChildFile (name + ".urpreset");
        check (proc.loadUserPreset (f) && std::abs (proc.apvts.getParameter ("ghost")->getValue() - 0.9f) < 1e-4f, "user preset loads its values");
        f.deleteFile();
    }

    juce::VST3PluginFormat vst3;
    for (int i = 2; i < argc; ++i)
    {
        juce::OwnedArray<juce::PluginDescription> found;
        vst3.findAllTypesForFile (found, argv[i]);
        check (found.size() == 1, "found plugin in " + juce::String (argv[i]));
        if (found.isEmpty()) continue;
        juce::String err;
        auto inst = vst3.createInstanceFromDescription (*found[0], 48000.0, 512, err);
        check (inst != nullptr, "instantiated " + found[0]->name + " " + err);
        if (inst == nullptr) continue;
        std::printf ("      %s: instrument=%d outputs=%d midiIn=%d programs=%d\n", found[0]->name.toRawUTF8(), (int) found[0]->isInstrument,
                     inst->getTotalNumOutputChannels(), (int) inst->acceptsMidi(), inst->getNumPrograms());
        inst->prepareToPlay (48000.0, 512);
        juce::AudioBuffer<float> b (juce::jmax (2, inst->getTotalNumOutputChannels()), 512);
        juce::MidiBuffer m;
        double pk = 0;
        for (int k = 0; k < 60; ++k)
        {
            b.clear(); m.clear();
            if (k == 0) m.addEvent (juce::MidiMessage::noteOn (1, 36, (juce::uint8) 110), 0);
            inst->processBlock (b, m);
            pk = juce::jmax (pk, (double) b.getMagnitude (0, 512));
        }
        check (pk > 0.01, found[0]->name + " makes sound (peak " + juce::String (pk, 3) + ")");
        std::unique_ptr<juce::AudioProcessorEditor> ed (inst->createEditorIfNeeded());
        check (ed != nullptr, "editor opens");
        ed.reset();
        inst->releaseResources();
    }
    return failures == 0 ? 0 : 1;
}

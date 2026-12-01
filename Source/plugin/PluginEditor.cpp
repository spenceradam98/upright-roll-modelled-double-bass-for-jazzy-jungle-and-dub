#include "PluginEditor.h"
#include "Presets.h"

using namespace juce;

namespace ur
{
// ---- StringView ------------------------------------------------------------------------------

StringView::StringView (UprightRollProcessor& p, UprightRollContent& o) : proc (p), owner (o)
{
    setTooltip ("The string, nut on the left, bridge on the right. The marker is where the finger plucks (Pluck Position). "
                "The lamps show which finger played the last note: fast repeats inside the Roll Window alternate index and middle.");
}

void StringView::tick()
{
    proc.getEngine().copyScope (buf.data(), (int) buf.size());
    double s = 0;
    for (float v : buf) s += (double) v * v;
    const float rms = (float) std::sqrt (s / (double) buf.size());
    level = jmax (rms, level * 0.85f);
    phase += 1.7f;
    if (phase > MathConstants<float>::twoPi) phase -= MathConstants<float>::twoPi;
    repaint();
}

void StringView::paint (Graphics& g)
{
    const auto& t = owner.theme();
    auto r = getLocalBounds().toFloat();
    g.setColour (t.scopeBg);
    g.fillRoundedRectangle (r, t.corner * 0.6f);

    // fingerboard, nut and bridge
    const float x0 = r.getX() + 18, x1 = r.getRight() - 18, cy = r.getY() + r.getHeight() * 0.45f;
    g.setColour (t.track.brighter (0.1f));
    g.fillRoundedRectangle (x0, cy - 16, (x1 - x0) * 0.62f, 32, 4);
    g.setColour (t.textDim);
    g.fillRect (x0 - 4, cy - 20, 4.0f, 40.0f);
    Path bridge; bridge.addTriangle (x1, cy - 2, x1 - 9, cy + 22, x1 + 9, cy + 22);
    g.fillPath (bridge);

    // the string: fundamental plus a little second harmonic, swinging with the level
    const float amp = jmin (1.0f, level * 6.0f) * 18.0f;
    Path p;
    for (int i = 0; i <= 120; ++i)
    {
        const float u = i / 120.0f;
        const float y = cy + amp * (std::sin (MathConstants<float>::pi * u) * std::sin (phase)
                                    + 0.3f * std::sin (MathConstants<float>::twoPi * u) * std::sin (phase * 2.0f + 0.7f));
        const float x = x0 + (x1 - x0) * u;
        if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
    }
    g.setColour (t.scope.withAlpha (0.25f));
    g.strokePath (p, PathStrokeType (5.0f));
    g.setColour (t.scope);
    g.strokePath (p, PathStrokeType (1.8f));

    // pluck position marker (measured from the bridge)
    const float pos = proc.apvts.getRawParameterValue ("pluck_pos")->load();
    const float mx = x1 - (x1 - x0) * pos;
    g.setColour (t.accent2.withAlpha (0.8f));
    g.drawLine (mx, cy - 26, mx, cy + 26, 1.5f);
    g.fillEllipse (mx - 4, cy - 30, 8, 8);

    // finger lamps
    const auto& e = proc.getEngine();
    const bool gate = e.noteSounding();
    const char* names[] = { "INDEX", "MIDDLE", "GHOST" };
    for (int i = 0; i < 3; ++i)
    {
        const bool lit = gate && (i < 2 ? e.lastFinger() == i && ! e.lastNoteGhost() : e.lastNoteGhost());
        auto lamp = Rectangle<float> (x0 + i * 110.0f, r.getBottom() - 24, 12, 12);
        if (lit) { g.setColour (t.accent.withAlpha (0.35f)); g.fillEllipse (lamp.expanded (4)); }
        g.setColour (lit ? t.accent : t.track);
        g.fillEllipse (lamp);
        g.setColour (t.textDim);
        g.setFont (Font (FontOptions (11.0f, Font::bold)));
        g.drawText (names[i], (int) lamp.getRight() + 6, (int) lamp.getY() - 2, 80, 16, Justification::centredLeft);
    }
}

// ---- Scope -------------------------------------------------------------------------------------

void Scope::paint (Graphics& g)
{
    const auto& t = owner.theme();
    auto r = getLocalBounds().toFloat();
    g.setColour (t.scopeBg);
    g.fillRoundedRectangle (r, t.corner * 0.6f);
    g.setColour (t.scope.withAlpha (0.12f));
    for (int i = 1; i < 4; ++i) g.drawHorizontalLine ((int) (r.getHeight() * i / 4), 4.0f, r.getWidth() - 4);

    proc.getEngine().copyScope (buf.data(), (int) buf.size());
    const int show = 900;
    int start = (int) buf.size() - show - 1;
    for (int i = start; i > 1; --i)
        if (buf[(size_t) i - 1] < 0 && buf[(size_t) i] >= 0) { start = i; break; }
    float pk = 0.05f;
    for (int i = 0; i < show; ++i) pk = jmax (pk, std::abs (buf[(size_t) (start + i)]));
    Path p;
    for (int i = 0; i < show; ++i)
    {
        const float x = r.getX() + 4 + (r.getWidth() - 8) * i / (float) (show - 1);
        const float y = r.getCentreY() - buf[(size_t) (start + i)] / pk * r.getHeight() * 0.42f;
        if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
    }
    g.setColour (t.scope.withAlpha (0.25f));
    g.strokePath (p, PathStrokeType (4.0f));
    g.setColour (t.scope);
    g.strokePath (p, PathStrokeType (1.6f));
}

// ---- Content ---------------------------------------------------------------------------------

UprightRollContent::UprightRollContent (UprightRollProcessor& p)
    : proc (p), stringView (p, *this), scope (p, *this),
      keyboard (p.keyboardState, MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&lnf);

    addKnob ("POSITION", "pluck_pos", "Where the finger plucks, as a fraction of the string from the bridge. Near the bridge is thin and "
                                       "punchy, over the fingerboard is round and hollow.");
    addKnob ("STRENGTH", "strength", "How hard the finger digs in: louder, brighter, a shorter attack and a little sharp pitch at the start.");
    addKnob ("NOISE", "finger_noise", "Finger noise: the flick on each pluck, the squeak on slides and the thump when the finger lifts.");
    addKnob ("GHOST", "ghost", "Ghost notes: notes played softer than this become short muted plucks. At 100% everything under velocity 64 is a ghost.");
    addKnob ("SUSTAIN", "sustain", "How long a held note rings (time to fade by 60 dB).");
    addKnob ("RELEASE", "release", "How fast the string is damped when you let go of the key.");
    addKnob ("SLIDE", "slide", "Slide time. Only overlapping (legato) notes slide on the string; detached notes are new plucks.");
    addKnob ("ROLL", "roll_window", "Notes closer together than this alternate between index and middle finger, so rolls sound played. 0 = always index.");
    addKnob ("BODY", "body", "Size of the wooden body: small and boxy to big and booming. Affects the mic only.");
    addKnob ("MIC / PU", "blend", "Blend from a mic on the body (woody, airy, finger noise) to the pickup (round, deep, sits under a dub mix).");
    addKnob ("LOW BOOST", "low_boost", "Low shelf for sound-system weight.");
    addKnob ("OCTAVE", "octave", "Transposes the bass by octaves.");
    addKnob ("BEND", "bend_range", "Pitch wheel range in semitones.");
    addKnob ("OUTPUT", "output", "Output level.").slider.getProperties().set ("bipolar", true);

    addAndMakeVisible (stringView);
    addAndMakeVisible (scope);

    keyboard.setAvailableRange (24, 72);
    keyboard.setLowestVisibleKey (24);
    keyboard.setOctaveForMiddleC (4);
    keyboard.setKeyWidth (W / 28.0f - 0.5f);
    addAndMakeVisible (keyboard);

    addAndMakeVisible (presetButton);
    presetButton.onClick = [this] { showPresetMenu(); };
    presetButton.setTooltip ("Presets");
    for (auto* b : { &prevButton, &nextButton, &saveButton }) addAndMakeVisible (*b);
    prevButton.onClick = [this] { proc.stepPreset (-1); };
    nextButton.onClick = [this] { proc.stepPreset (1); };
    saveButton.onClick = [this] { savePresetDialog(); };

    for (size_t i = 0; i < themes().size(); ++i) themeBox.addItem (themes()[i].name, (int) i + 1);
    themeBox.onChange = [this] { applyTheme (themeBox.getSelectedItemIndex()); };
    addAndMakeVisible (themeBox);
    themeBox.setTooltip ("UI theme");
    const float scales[] = { 0.75f, 1.0f, 1.25f, 1.5f };
    for (int i = 0; i < 4; ++i) scaleBox.addItem (String (roundToInt (scales[i] * 100)) + "%", i + 1);
    scaleBox.setSelectedItemIndex (proc.uiScale < 0.9f ? 0 : proc.uiScale < 1.1f ? 1 : proc.uiScale < 1.4f ? 2 : 3, dontSendNotification);
    scaleBox.onChange = [this, scales]
    {
        proc.uiScale = scales[jlimit (0, 3, scaleBox.getSelectedItemIndex())];
        if (onScaleChange) onScaleChange (proc.uiScale);
    };
    addAndMakeVisible (scaleBox);
    scaleBox.setTooltip ("UI size");

    noteLabel.setJustificationType (Justification::centred);
    addAndMakeVisible (noteLabel);

    themeBox.setSelectedItemIndex (jlimit (0, (int) themes().size() - 1, proc.themeIndex), dontSendNotification);
    applyTheme (themeBox.getSelectedItemIndex());
    setSize (W, H);
    startTimerHz (30);
}

UprightRollContent::~UprightRollContent()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

UprightRollContent::Knob& UprightRollContent::addKnob (const String& label, const char* paramId, const String& tip)
{
    auto k = std::make_unique<Knob>();
    k->label = label.trim();
    k->slider.setName (label);
    k->slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    k->slider.setTextBoxStyle (Slider::TextBoxBelow, false, 80, 16);
    k->slider.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
    k->slider.setTooltip (tip);
    k->slider.setPopupDisplayEnabled (false, false, this);
    addAndMakeVisible (k->slider);
    k->attach = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, paramId, k->slider);
    if (auto* p = proc.apvts.getParameter (paramId))
        k->slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
    knobs.push_back (std::move (k));
    return *knobs.back();
}

UprightRollContent::Knob* UprightRollContent::knob (const String& label)
{
    for (auto& k : knobs) if (k->slider.getName() == label) return k.get();
    jassertfalse;
    return nullptr;
}

void UprightRollContent::placeKnobs (const std::vector<Knob*>& list, Rectangle<int> area)
{
    const int n = (int) list.size();
    const int w = area.getWidth() / jmax (1, n);
    for (int i = 0; i < n; ++i)
        list[(size_t) i]->slider.setBounds (Rectangle<int> (area.getX() + i * w, area.getY() + 16, w, area.getHeight() - 16).reduced (4, 0));
}

void UprightRollContent::resized()
{
    panels.clear();
    auto panel = [this] (const String& title, int x, int y, int w, int h) { panels.push_back ({ title, { x, y, w, h } }); return Rectangle<int> (x + 10, y + 26, w - 20, h - 34); };

    presetButton.setBounds (370, 16, 260, 32);
    prevButton.setBounds (334, 16, 32, 32);
    nextButton.setBounds (634, 16, 32, 32);
    saveButton.setBounds (672, 16, 64, 32);
    themeBox.setBounds (W - 250, 20, 140, 26);
    scaleBox.setBounds (W - 102, 20, 82, 26);

    const int knobH = 106;
    auto pl = panel ("PLUCK", 16, 76, 480, 144);
    placeKnobs ({ knob ("POSITION"), knob ("STRENGTH"), knob ("NOISE"), knob ("GHOST") }, pl.withHeight (knobH));
    auto st = panel ("STRING", 508, 76, 476, 144);
    placeKnobs ({ knob ("SUSTAIN"), knob ("RELEASE"), knob ("SLIDE"), knob ("ROLL") }, st.withHeight (knobH));

    auto sv = panel ("THE STRING", 16, 232, 590, 150);
    stringView.setBounds (sv.withTrimmedTop (-2));
    auto tone = panel ("BODY & PICKUP", 618, 232, 366, 150);
    placeKnobs ({ knob ("BODY"), knob ("MIC / PU"), knob ("LOW BOOST") }, tone.withHeight (knobH));

    auto play = panel ("PLAYING", 16, 394, 400, 150);
    placeKnobs ({ knob ("OCTAVE"), knob ("BEND") }, play.withWidth (200).withHeight (knobH));
    noteLabel.setBounds (play.getX() + 210, play.getY() + 20, play.getWidth() - 210, 60);
    auto out = panel ("OUTPUT", 428, 394, 556, 150);
    placeKnobs ({ knob ("OUTPUT") }, out.withWidth (100).withHeight (knobH));
    scope.setBounds (out.getX() + 110, out.getY() + 2, out.getWidth() - 110, out.getHeight() - 4);

    keyboard.setBounds (16, 556, W - 32, H - 556 - 12);
    background = {};
}

void UprightRollContent::paint (Graphics& g)
{
    const auto& t = theme();
    if (background.isNull())
    {
        background = Image (Image::ARGB, W, H, true);
        Graphics bg (background);
        lnf.paintBackdrop (bg, W, H);
    }
    g.drawImageAt (background, 0, 0);

    g.setColour (t.accent);
    g.setFont (Font (FontOptions (32.0f, Font::bold)).withExtraKerningFactor (0.05f));
    g.drawText ("UPRIGHT ROLL", 18, 10, 310, 40, Justification::centredLeft);
    g.setColour (t.textDim);
    g.setFont (Font (FontOptions (11.0f, Font::bold)).withExtraKerningFactor (0.2f));
    g.drawText ("MODELLED DOUBLE BASS", 20, 46, 300, 14, Justification::centredLeft);

    for (const auto& p : panels)
    {
        auto r = p.bounds.toFloat();
        g.setColour (Colours::black.withAlpha (0.18f));
        g.fillRoundedRectangle (r.translated (0, 3), t.corner);
        g.setColour (t.panel);
        g.fillRoundedRectangle (r, t.corner);
        g.setColour (t.panelEdge);
        g.drawRoundedRectangle (r.reduced (0.5f), t.corner, 1.2f);
        g.setColour (t.accent);
        g.setFont (Font (FontOptions (12.0f, Font::bold)).withExtraKerningFactor (0.12f));
        g.drawText (p.title, p.bounds.getX() + 12, p.bounds.getY() + 6, p.bounds.getWidth() - 24, 16, Justification::centredLeft);
    }

    g.setFont (Font (FontOptions (11.0f, Font::bold)).withExtraKerningFactor (0.08f));
    for (const auto& k : knobs)
    {
        auto b = k->slider.getBounds();
        g.setColour (t.textDim);
        g.drawText (k->label, b.getX() - 6, b.getY() - 16, b.getWidth() + 12, 14, Justification::centred);
    }

    g.setColour (t.textDim);
    g.setFont (Font (FontOptions (11.0f, Font::bold)));
    g.drawText ("LAST NOTE", noteLabel.getX(), noteLabel.getBottom() + 4, noteLabel.getWidth(), 14, Justification::centred);
}

void UprightRollContent::applyTheme (int index)
{
    index = jlimit (0, (int) themes().size() - 1, index);
    proc.themeIndex = index;
    lnf.setTheme (themes()[(size_t) index]);
    const auto& t = theme();
    for (auto& k : knobs)
    {
        k->slider.setColour (Slider::textBoxTextColourId, t.text);
        k->slider.setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    }
    noteLabel.setColour (Label::textColourId, t.text);
    noteLabel.setFont (Font (FontOptions (26.0f, Font::bold)));
    background = {};
    sendLookAndFeelChange();
    repaint();
}

void UprightRollContent::showPresetMenu()
{
    PopupMenu m;
    m.addSectionHeader ("Factory");
    const auto& f = factoryPresets();
    for (int i = 0; i < (int) f.size(); ++i) m.addItem (i + 1, f[(size_t) i].name, true, proc.getPresetName() == String (f[(size_t) i].name));
    const auto users = proc.userPresets();
    if (! users.isEmpty())
    {
        m.addSectionHeader ("User");
        for (int i = 0; i < users.size(); ++i) m.addItem (1000 + i, users[i].getFileNameWithoutExtension());
    }
    m.addSeparator();
    m.addItem (2000, "Reveal preset folder");
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (presetButton), [this, users] (int r)
    {
        if (r >= 1 && r < 1000) proc.loadFactoryPreset (r - 1);
        else if (r >= 1000 && r < 2000) proc.loadUserPreset (users[r - 1000]);
        else if (r == 2000) { auto d = UprightRollProcessor::userPresetFolder(); d.createDirectory(); d.revealToUser(); }
    });
}

void UprightRollContent::savePresetDialog()
{
    saveWindow = std::make_unique<AlertWindow> ("Save preset", "Name:", MessageBoxIconType::NoIcon, this);
    saveWindow->addTextEditor ("name", proc.getPresetName());
    saveWindow->addButton ("Save", 1, KeyPress (KeyPress::returnKey));
    saveWindow->addButton ("Cancel", 0, KeyPress (KeyPress::escapeKey));
    saveWindow->enterModalState (true, ModalCallbackFunction::create ([this] (int r)
    {
        if (r == 1 && saveWindow != nullptr) proc.saveUserPreset (saveWindow->getTextEditorContents ("name"));
        saveWindow.reset();
    }), false);
}

void UprightRollContent::timerCallback()
{
    stringView.tick();
    scope.repaint();
    const auto name = proc.getPresetName();
    if (name != shownPreset) { shownPreset = name; presetButton.setButtonText (name); }
    const auto& e = proc.getEngine();
    const int note = e.lastNote();
    noteLabel.setText (note >= 0 && e.noteSounding() ? MidiMessage::getMidiNoteName (note, true, true, 4) : String ("-"), dontSendNotification);
}

// ---- Editor ----------------------------------------------------------------------------------

UprightRollEditor::UprightRollEditor (UprightRollProcessor& p) : AudioProcessorEditor (p), proc (p), content (p)
{
    addAndMakeVisible (content);
    content.onScaleChange = [this] (float s) { setScale (s); };
    setScale (proc.uiScale);
}

void UprightRollEditor::setScale (float s)
{
    content.setTransform (AffineTransform::scale (s));
    setSize (roundToInt (UprightRollContent::W * s), roundToInt (UprightRollContent::H * s));
}

void UprightRollEditor::resized() { content.setBounds (0, 0, UprightRollContent::W, UprightRollContent::H); }
} // namespace ur

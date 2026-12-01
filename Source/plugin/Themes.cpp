#include "Themes.h"

using namespace juce;

namespace ur
{
const std::vector<Theme>& themes()
{
    static const std::vector<Theme> list = []
    {
        std::vector<Theme> v;
        Theme t;

        // Late Set: a smoky club after midnight, brass knobs under one warm spotlight
        t = {};
        t.name = "Late Set";
        t.bgTop = Colour (0xff10131c); t.bgBottom = Colour (0xff1f1a17);
        t.panel = Colour (0xd0181a22); t.panelEdge = Colour (0xffc89b4a).withAlpha (0.55f);
        t.text = Colour (0xfff1e4cc); t.textDim = Colour (0xffa59a8a);
        t.accent = Colour (0xffe0b25c); t.accent2 = Colour (0xffd9763a);
        t.knobFace = Colour (0xffc89b4a); t.knobRim = Colour (0xff5a3d12); t.track = Colour (0xff2c2a30);
        t.scopeBg = Colour (0xff0a0b10); t.scope = Colour (0xffe0b25c); t.stepOff = Colour (0xff2a2730); t.stepOn = Colour (0xffd9763a);
        t.knobStyle = 0; t.texture = 1; t.corner = 7.0f;
        v.push_back (t);

        // Rosewood: the instrument itself, maple-cream plates on a dark varnished body
        t = {};
        t.name = "Rosewood";
        t.bgTop = Colour (0xff4a2516); t.bgBottom = Colour (0xff2a140b);
        t.panel = Colour (0xffeee2c8); t.panelEdge = Colour (0xff8a5a32);
        t.text = Colour (0xff2b1a0e); t.textDim = Colour (0xff7d6047);
        t.accent = Colour (0xffb5482a); t.accent2 = Colour (0xff3d6b4f);
        t.knobFace = Colour (0xff1d1510); t.knobRim = Colour (0xffd9c49a); t.track = Colour (0x33000000);
        t.scopeBg = Colour (0xff24140a); t.scope = Colour (0xfff0b46a); t.stepOff = Colour (0xffd8c8a6); t.stepOn = Colour (0xffb5482a);
        t.knobStyle = 3; t.texture = 4; t.corner = 5.0f;
        v.push_back (t);

        // Yard: a dub sound system at night, speaker cloth with red, gold and green lamps
        t = {};
        t.name = "Yard";
        t.bgTop = Colour (0xff121512); t.bgBottom = Colour (0xff0b0d0b);
        t.panel = Colour (0xe0191d19); t.panelEdge = Colour (0xff3c5a36);
        t.text = Colour (0xffe9eadf); t.textDim = Colour (0xff97a08f);
        t.accent = Colour (0xfff2c230); t.accent2 = Colour (0xffd8342c);
        t.knobFace = Colour (0xff2e8b45); t.knobRim = Colour (0xff0d1a10); t.track = Colour (0xff283028);
        t.scopeBg = Colour (0xff060806); t.scope = Colour (0xfff2c230); t.stepOff = Colour (0xff263026); t.stepOn = Colour (0xffd8342c);
        t.knobStyle = 1; t.texture = 2; t.corner = 10.0f;
        v.push_back (t);

        // Pickup: bass amp head, brushed steel, black plates, a green power lamp
        t = {};
        t.name = "Pickup";
        t.bgTop = Colour (0xffb4b7ba); t.bgBottom = Colour (0xff767a7f);
        t.panel = Colour (0xf0141516); t.panelEdge = Colour (0xff4a4d51);
        t.text = Colour (0xffeceff1); t.textDim = Colour (0xff9aa0a6);
        t.accent = Colour (0xff47d18c); t.accent2 = Colour (0xffd6dde3);
        t.knobFace = Colour (0xffc9ced3); t.knobRim = Colour (0xff5d6166); t.track = Colour (0xff33363a);
        t.scopeBg = Colour (0xff060707); t.scope = Colour (0xff47d18c); t.stepOff = Colour (0xff2a2c2e); t.stepOn = Colour (0xff47d18c);
        t.knobStyle = 2; t.texture = 3; t.corner = 3.0f;
        v.push_back (t);
        return v;
    }();
    return list;
}

RollLookAndFeel::RollLookAndFeel() { setTheme (themes().front()); }

void RollLookAndFeel::setTheme (const Theme& th)
{
    t = th;
    const bool lightPanel = t.panel.getPerceivedBrightness() > 0.55f && t.panel.getFloatAlpha() > 0.8f;
    const auto popupBg = lightPanel ? t.panel.brighter (0.05f).withAlpha (1.0f) : t.bgTop.darker (0.4f).withAlpha (1.0f);
    const auto popupText = lightPanel ? t.text : Colour (0xfff2f2f2);
    setColour (ComboBox::backgroundColourId, Colours::transparentBlack);
    setColour (ComboBox::textColourId, t.text);
    setColour (ComboBox::outlineColourId, t.panelEdge);
    setColour (ComboBox::arrowColourId, t.textDim);
    setColour (PopupMenu::backgroundColourId, popupBg);
    setColour (PopupMenu::textColourId, popupText);
    setColour (PopupMenu::headerTextColourId, t.accent);
    setColour (PopupMenu::highlightedBackgroundColourId, t.accent.withAlpha (0.4f));
    setColour (PopupMenu::highlightedTextColourId, lightPanel ? Colours::black : Colours::white);
    setColour (TextButton::textColourOffId, t.text);
    setColour (TextButton::textColourOnId, t.text);
    setColour (TextButton::buttonColourId, Colours::transparentBlack);
    setColour (Label::textColourId, t.text);
    setColour (Slider::textBoxTextColourId, t.text);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (TextEditor::backgroundColourId, popupBg);
    setColour (TextEditor::textColourId, popupText);
    setColour (TextEditor::outlineColourId, t.panelEdge);
    setColour (TextEditor::highlightColourId, t.accent.withAlpha (0.4f));
    setColour (CaretComponent::caretColourId, t.accent);
    setColour (AlertWindow::backgroundColourId, popupBg);
    setColour (AlertWindow::textColourId, popupText);
    setColour (TooltipWindow::backgroundColourId, popupBg);
    setColour (TooltipWindow::textColourId, popupText);
    setColour (MidiKeyboardComponent::keyDownOverlayColourId, t.accent.withAlpha (0.7f));
    setColour (MidiKeyboardComponent::mouseOverKeyOverlayColourId, t.accent.withAlpha (0.25f));
    setColour (MidiKeyboardComponent::whiteNoteColourId, Colour (0xfff4f1ea));
    setColour (MidiKeyboardComponent::blackNoteColourId, Colour (0xff1a1a1a));
    setColour (MidiKeyboardComponent::keySeparatorLineColourId, Colour (0x55000000));
    setColour (MidiKeyboardComponent::shadowColourId, Colour (0x33000000));
    setColour (MidiKeyboardComponent::textLabelColourId, Colour (0xff777777));
}

void RollLookAndFeel::paintBackdrop (Graphics& g, int w, int h) const
{
    g.setGradientFill (ColourGradient (t.bgTop, 0, 0, t.bgBottom, 0, (float) h, false));
    g.fillAll();
    Random rnd (7);
    switch (t.texture)
    {
        case 1:   // club haze: one warm spotlight from above and drifting dust
            g.setGradientFill (ColourGradient (t.accent.withAlpha (0.22f), w * 0.5f, -40, t.accent.withAlpha (0.0f), w * 0.5f, h * 0.9f, true));
            g.fillAll();
            for (int i = 0; i < w * h / 1400; ++i)
            {
                const float s = rnd.nextFloat() < 0.1f ? 2.0f : 1.0f;
                g.setColour (t.text.withAlpha (0.05f + 0.18f * rnd.nextFloat() * rnd.nextFloat()));
                g.fillEllipse (rnd.nextFloat() * w, rnd.nextFloat() * h, s, s);
            }
            break;
        case 2:   // speaker grille cloth: a fine weave with a stripe of lamp colours
        {
            for (int y = 0; y < h; y += 3) { g.setColour (Colours::white.withAlpha (0.025f)); g.drawHorizontalLine (y, 0, (float) w); }
            for (int x = 0; x < w; x += 3) { g.setColour (Colours::black.withAlpha (0.18f)); g.drawVerticalLine (x, 0, (float) h); }
            const Colour stripe[] = { Colour (0xffd8342c), Colour (0xfff2c230), Colour (0xff2e8b45) };
            for (int i = 0; i < 3; ++i) { g.setColour (stripe[i].withAlpha (0.55f)); g.fillRect (0, 62 + i * 3, w, 3); }
            break;
        }
        case 3:   // brushed metal
            for (int y = 0; y < h; ++y)
            {
                g.setColour ((rnd.nextBool() ? Colours::white : Colours::black).withAlpha (0.02f + 0.05f * rnd.nextFloat()));
                g.drawHorizontalLine (y, 0, (float) w);
            }
            g.setColour (Colours::black.withAlpha (0.35f));
            for (auto p : { Point<float> (10, 10), Point<float> ((float) w - 20, 10), Point<float> (10, (float) h - 20), Point<float> ((float) w - 20, (float) h - 20) })
            { g.fillEllipse (p.x, p.y, 10, 10); g.setColour (Colours::white.withAlpha (0.4f)); g.drawLine (p.x + 2, p.y + 5, p.x + 8, p.y + 5, 1.5f); g.setColour (Colours::black.withAlpha (0.35f)); }
            break;
        case 4:   // wood panelling: vertical boards with grain
            for (int x = 0; x < w; x += 64)
            {
                g.setColour (Colours::black.withAlpha (0.35f)); g.fillRect (x, 0, 2, h);
                for (int i = 0; i < 9; ++i)
                {
                    const float gx = (float) x + 6 + rnd.nextFloat() * 52;
                    Path p; p.startNewSubPath (gx, 0);
                    const float amp = 1 + rnd.nextFloat() * 3, f = 0.006f + rnd.nextFloat() * 0.01f, ph = rnd.nextFloat() * 6;
                    for (int y = 0; y <= h; y += 14) p.lineTo (gx + amp * std::sin (y * f + ph), (float) y);
                    g.setColour ((rnd.nextBool() ? Colours::black : Colour (0xffffd9a0)).withAlpha (0.06f + 0.06f * rnd.nextFloat()));
                    g.strokePath (p, PathStrokeType (0.7f + rnd.nextFloat()));
                }
            }
            break;
        default: break;
    }
}

void RollLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float start, float end, Slider& s)
{
    auto b = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (3.0f);
    const float d = jmin (b.getWidth(), b.getHeight());
    const auto c = b.getCentre();
    const float r = d * 0.5f;
    const float angle = start + pos * (end - start);
    const bool bipolar = s.getProperties()["bipolar"];
    const float from = bipolar ? (start + end) * 0.5f : start;
    const auto acc = s.isEnabled() ? t.accent : t.textDim;
    auto arc = [&] (float rad, float a0, float a1, Colour col, float thick)
    {
        Path p;
        p.addCentredArc (c.x, c.y, rad, rad, 0.0f, jmin (a0, a1), jmax (a0, a1), true);
        g.setColour (col);
        g.strokePath (p, PathStrokeType (thick, PathStrokeType::curved, PathStrokeType::rounded));
    };

    switch (t.knobStyle)
    {
        case 1:   // yard: flat cap, thick lamp-coloured arc
        {
            arc (r - 3, start, end, t.track, 5.0f);
            arc (r - 3, from, angle, acc, 5.0f);
            auto face = Rectangle<float> (d * 0.58f, d * 0.58f).withCentre (c);
            g.setColour (Colours::black.withAlpha (0.12f)); g.fillEllipse (face.translated (0, 2.5f));
            g.setColour (t.knobFace); g.fillEllipse (face);
            g.setColour (Colours::white); g.fillEllipse (Rectangle<float> (d * 0.12f, d * 0.12f).withCentre (c.getPointOnCircumference (d * 0.18f, angle)));
            break;
        }
        case 2:   // chrome knurled knob with a red line
        {
            arc (r - 2, start, end, t.track, 3.0f);
            arc (r - 2, from, angle, acc, 3.0f);
            auto face = Rectangle<float> (d * 0.7f, d * 0.7f).withCentre (c);
            g.setColour (Colours::black.withAlpha (0.45f)); g.fillEllipse (face.translated (1.0f, 2.0f));
            g.setGradientFill (ColourGradient (Colours::white, face.getX(), face.getY(), t.knobRim, face.getRight(), face.getBottom(), false));
            g.fillEllipse (face);
            g.setColour (Colours::black.withAlpha (0.25f));
            for (int i = 0; i < 24; ++i)
            {
                const float a = angle + i * MathConstants<float>::twoPi / 24.0f;
                g.drawLine (Line<float> (c.getPointOnCircumference (d * 0.3f, a), c.getPointOnCircumference (d * 0.35f, a)), 1.0f);
            }
            g.setColour (t.knobFace.brighter (0.3f)); g.fillEllipse (face.reduced (d * 0.07f));
            g.setColour (t.accent);
            g.drawLine (Line<float> (c.getPointOnCircumference (d * 0.06f, angle), c.getPointOnCircumference (d * 0.27f, angle)), 2.5f);
            break;
        }
        case 3:   // rosewood: chicken-head on a skirt with ticks
        {
            for (int i = 0; i <= 10; ++i)
            {
                const float a = start + (end - start) * i / 10.0f;
                g.setColour (t.text.withAlpha (i % 5 == 0 ? 0.75f : 0.4f));
                g.drawLine (Line<float> (c.getPointOnCircumference (r - 1, a), c.getPointOnCircumference (r - (i % 5 == 0 ? 6.0f : 4.0f), a)), 1.2f);
            }
            auto skirt = Rectangle<float> (d * 0.72f, d * 0.72f).withCentre (c);
            g.setColour (Colours::black.withAlpha (0.35f)); g.fillEllipse (skirt.translated (1.5f, 2.5f));
            g.setGradientFill (ColourGradient (t.knobRim.brighter (0.2f), skirt.getX(), skirt.getY(), t.knobRim.darker (0.3f), skirt.getRight(), skirt.getBottom(), false));
            g.fillEllipse (skirt);
            Path head;
            head.addRoundedRectangle (-d * 0.09f, -d * 0.40f, d * 0.18f, d * 0.62f, d * 0.08f);
            g.setColour (t.knobFace);
            g.fillPath (head, AffineTransform::rotation (angle).translated (c));
            g.setColour (acc);
            g.drawLine (Line<float> (c.getPointOnCircumference (d * 0.18f, angle), c.getPointOnCircumference (d * 0.36f, angle)), 2.0f);
            break;
        }
        default:  // late set: brass dome with a glowing amber arc
        {
            arc (r - 3, start, end, t.track, 4.0f);
            if (s.isEnabled()) arc (r - 3, from, angle, t.accent2.withAlpha (0.25f), 9.0f);
            arc (r - 3, from, angle, t.accent2, 3.0f);
            auto face = Rectangle<float> (d * 0.64f, d * 0.64f).withCentre (c);
            g.setColour (Colours::black.withAlpha (0.45f)); g.fillEllipse (face.translated (0, 2.5f));
            g.setGradientFill (ColourGradient (t.knobFace.brighter (0.6f), face.getX() + face.getWidth() * 0.3f, face.getY() + face.getHeight() * 0.25f,
                                               t.knobRim, face.getRight(), face.getBottom(), true));
            g.fillEllipse (face);
            g.setColour (t.bgTop);
            g.drawLine (Line<float> (c.getPointOnCircumference (d * 0.08f, angle), c.getPointOnCircumference (d * 0.29f, angle)), 2.6f);
            break;
        }
    }
}

void RollLookAndFeel::drawToggleButton (Graphics& g, ToggleButton& b, bool highlighted, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();
    const float h = jmin (r.getHeight(), 18.0f);
    auto led = Rectangle<float> (h - 4, h - 4).withPosition (r.getX() + 2, r.getCentreY() - (h - 4) * 0.5f);
    if (on) { g.setColour (t.accent.withAlpha (0.3f)); g.fillEllipse (led.expanded (3)); }
    g.setColour (on ? t.accent : t.track);
    g.fillEllipse (led);
    g.setColour (t.panelEdge.withAlpha (highlighted ? 1.0f : 0.7f));
    g.drawEllipse (led, 1.0f);
    g.setColour (t.text);
    g.setFont (Font (FontOptions (12.0f, Font::bold)));
    g.drawText (b.getButtonText(), r.withTrimmedLeft (h + 4).toNearestInt(), Justification::centredLeft);
}

void RollLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool highlighted, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();
    auto fill = on ? t.accent.withAlpha (0.55f) : t.panel.withAlpha (jmax (0.6f, t.panel.getFloatAlpha()));
    if (down) fill = fill.darker (0.15f); else if (highlighted) fill = fill.brighter (0.08f);
    g.setColour (fill);
    g.fillRoundedRectangle (r, jmin (t.corner, r.getHeight() * 0.5f));
    g.setColour (highlighted || on ? t.accent : t.panelEdge);
    g.drawRoundedRectangle (r, jmin (t.corner, r.getHeight() * 0.5f), 1.2f);
}

void RollLookAndFeel::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& box)
{
    auto r = Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (t.panel.withAlpha (1.0f).brighter (box.isMouseOver() ? 0.08f : 0.03f));
    g.fillRoundedRectangle (r, jmin (t.corner * 0.6f, r.getHeight() * 0.5f));
    g.setColour (t.panelEdge);
    g.drawRoundedRectangle (r, jmin (t.corner * 0.6f, r.getHeight() * 0.5f), 1.0f);
    Path arrow;
    const float ax = (float) w - 11.0f, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 4, ay - 2, ax + 4, ay - 2, ax, ay + 3);
    g.setColour (t.textDim);
    g.fillPath (arrow);
}

Font RollLookAndFeel::getComboBoxFont (ComboBox&) { return Font (FontOptions (12.5f)); }
Font RollLookAndFeel::getTextButtonFont (TextButton&, int h) { return Font (FontOptions (jmin (14.0f, (float) h * 0.55f), Font::bold)); }
Font RollLookAndFeel::getPopupMenuFont() { return Font (FontOptions (14.0f)); }
Font RollLookAndFeel::getLabelFont (Label& l) { return Font (FontOptions ((float) jmin (14, l.getHeight() - 4), Font::bold)); }
Font RollLookAndFeel::getSliderPopupFont (Slider&) { return Font (FontOptions (13.0f, Font::bold)); }

void RollLookAndFeel::drawBubble (Graphics& g, BubbleComponent&, const Point<float>&, const Rectangle<float>& body)
{
    g.setColour (findColour (TooltipWindow::backgroundColourId));
    g.fillRoundedRectangle (body, 4.0f);
    g.setColour (t.accent);
    g.drawRoundedRectangle (body, 4.0f, 1.0f);
}
} // namespace ur

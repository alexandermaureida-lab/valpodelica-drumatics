#include "PluginEditor.h"
#include "BinaryData.h"

using namespace drumatics;

namespace
{
    const juce::Colour kBg0 { 0xff070606 };
    const juce::Colour kBg1 { 0xff0f0c0b };
    const juce::Colour kPanel { 0xff120f0d };
    const juce::Colour kDim { 0xff7a6c62 };
    const juce::Colour kText { 0xffe3d6cb };

    juce::Font mono (float h, bool b = false) { return DrumaticsLookAndFeel::mono (h, b); }

    juce::Path chamfer (juce::Rectangle<float> r, float c)
    {
        juce::Path p;
        p.startNewSubPath (r.getX() + c, r.getY());
        p.lineTo (r.getRight(), r.getY());
        p.lineTo (r.getRight(), r.getBottom() - c);
        p.lineTo (r.getRight() - c, r.getBottom());
        p.lineTo (r.getX(), r.getBottom());
        p.lineTo (r.getX(), r.getY() + c);
        p.closeSubPath();
        return p;
    }

    void glowText (juce::Graphics& g, const juce::String& s, juce::Rectangle<int> r, juce::Justification j,
                   juce::Colour c, float spread = 2.0f)
    {
        g.setColour (c.withAlpha (0.10f));
        for (int dx = -2; dx <= 2; ++dx)
            for (int dy = -2; dy <= 2; ++dy)
                if (dx != 0 || dy != 0)
                    g.drawText (s, r.translated ((int) (dx * spread * 0.5f), (int) (dy * spread * 0.5f)), j, false);
        g.setColour (c);
        g.drawText (s, r, j, false);
    }

    void drawPanel (juce::Graphics& g, juce::Rectangle<int> ri, const juce::String& title,
                    const juce::String& code, juce::Colour accent)
    {
        auto r = ri.toFloat();
        auto p = chamfer (r, 10.0f);
        g.setGradientFill (juce::ColourGradient (kPanel.brighter (0.06f), r.getX(), r.getY(),
                                                 kPanel.darker (0.3f), r.getX(), r.getBottom(), false));
        g.fillPath (p);
        g.setColour (accent.withAlpha (0.22f));
        g.strokePath (p, juce::PathStrokeType (1.0f));

        // esquinas HUD
        g.setColour (accent.withAlpha (0.85f));
        const float L = 14.0f;
        g.drawLine (r.getRight() - L, r.getY() + 0.5f, r.getRight() - 0.5f, r.getY() + 0.5f, 1.6f);
        g.drawLine (r.getRight() - 0.5f, r.getY(), r.getRight() - 0.5f, r.getY() + L, 1.6f);
        g.drawLine (r.getX() + 0.5f, r.getBottom() - L, r.getX() + 0.5f, r.getBottom() - 0.5f, 1.6f);
        g.drawLine (r.getX(), r.getBottom() - 0.5f, r.getX() + L, r.getBottom() - 0.5f, 1.6f);

        // pestaña de título
        g.setFont (DrumaticsLookAndFeel::mono (10.5f, true).withExtraKerningFactor (0.18f));
        const int tw = (int) (title.length() * 8.2f) + 34;
        auto tab = juce::Rectangle<float> (r.getX() + 14.0f, r.getY() - 1.0f, (float) tw, 16.0f);
        juce::Path tp;
        tp.startNewSubPath (tab.getX(), tab.getY());
        tp.lineTo (tab.getRight(), tab.getY());
        tp.lineTo (tab.getRight() - 8.0f, tab.getBottom());
        tp.lineTo (tab.getX() + 8.0f, tab.getBottom());
        tp.closeSubPath();
        g.setColour (accent.withAlpha (0.16f));
        g.fillPath (tp);
        g.setColour (accent);
        g.drawText ("// " + title, tab.toNearestInt().translated (12, 0), juce::Justification::centredLeft, false);

        g.setColour (kDim);
        g.setFont (DrumaticsLookAndFeel::mono (9.5f));
        g.drawText (code, ri.withTrimmedRight (20).withHeight (16).translated (0, 2), juce::Justification::centredRight, false);
    }
}

// ============================================================================
//  LookAndFeel
// ============================================================================
DrumaticsLookAndFeel::DrumaticsLookAndFeel()
{
    setColour (juce::PopupMenu::backgroundColourId, kBg1);
    setColour (juce::PopupMenu::textColourId, kText);
    setColour (juce::TooltipWindow::textColourId, kText);
}

juce::Font DrumaticsLookAndFeel::mono (float h, bool bold)
{
    return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), h,
                                          bold ? juce::Font::bold : juce::Font::plain));
}

void DrumaticsLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                          float a0, float a1, juce::Slider& s)
{
    const auto bounds = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (3.0f);
    const float R = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto c = bounds.getCentre();
    const float ang = a0 + pos * (a1 - a0);
    const bool over = s.isMouseOverOrDragging();

    // perilla mini de afinación (dentro de los pads): arco bipolar desde el centro
    if (s.getProperties().contains ("mini"))
    {
        const float ar = R * 0.86f, th = juce::jmax (2.0f, R * 0.17f);
        const float mid = (a0 + a1) * 0.5f;
        juce::Path track;
        track.addCentredArc (c.x, c.y, ar, ar, 0.0f, a0, a1, true);
        g.setColour (juce::Colour (0xff2a221d));
        g.strokePath (track, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (juce::Colour (0xff4a3d33));
        g.fillEllipse (c.x + ar * std::sin (mid) - 1.2f, c.y - ar * std::cos (mid) - 1.2f, 2.4f, 2.4f);
        if (std::abs (ang - mid) > 0.01f)
        {
            juce::Path val;
            val.addCentredArc (c.x, c.y, ar, ar, 0.0f, juce::jmin (mid, ang), juce::jmax (mid, ang), true);
            g.setColour (accent.withAlpha (0.25f));
            g.strokePath (val, juce::PathStrokeType (th * 2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour (accent);
            g.strokePath (val, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        const float br = R * 0.56f;
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2c241e), c.x, c.y - br, juce::Colour (0xff0a0807), c.x, c.y + br, false));
        g.fillEllipse (c.x - br, c.y - br, br * 2.0f, br * 2.0f);
        g.setColour (over ? accent : juce::Colour (0xff3a2f28));
        g.drawEllipse (c.x - br, c.y - br, br * 2.0f, br * 2.0f, 1.0f);
        g.setColour (over ? juce::Colours::white : kText);
        g.drawLine (c.x, c.y, c.x + br * 0.85f * std::sin (ang), c.y - br * 0.85f * std::cos (ang), 1.6f);
        return;
    }

    // marcas exteriores
    const int ticks = 31;
    for (int i = 0; i < ticks; ++i)
    {
        const float f = (float) i / (float) (ticks - 1);
        const float a = a0 + f * (a1 - a0);
        const bool lit = f <= pos + 1.0e-4f;
        const bool major = (i % 5) == 0;
        const float r0 = R * (major ? 0.86f : 0.90f), r1 = R;
        g.setColour (lit ? accent.withAlpha (major ? 1.0f : 0.75f) : juce::Colour (0xff2a221d));
        juce::Point<float> p0 (c.x + r0 * std::sin (a), c.y - r0 * std::cos (a));
        juce::Point<float> p1 (c.x + r1 * std::sin (a), c.y - r1 * std::cos (a));
        g.drawLine ({ p0, p1 }, major ? 1.8f : 1.1f);
    }

    // pista y arco de valor
    const float ar = R * 0.74f, th = juce::jmax (2.5f, R * 0.075f);
    juce::Path track;
    track.addCentredArc (c.x, c.y, ar, ar, 0.0f, a0, a1, true);
    g.setColour (juce::Colour (0xff1c1714));
    g.strokePath (track, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    if (pos > 0.001f)
    {
        juce::Path val;
        val.addCentredArc (c.x, c.y, ar, ar, 0.0f, a0, ang, true);
        g.setColour (accent.withAlpha (0.10f));
        g.strokePath (val, juce::PathStrokeType (th * 3.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (accent.withAlpha (0.25f));
        g.strokePath (val, juce::PathStrokeType (th * 2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (accent);
        g.strokePath (val, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // cuerpo
    const float br = R * 0.58f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff27201b), c.x, c.y - br,
                                             juce::Colour (0xff0a0807), c.x, c.y + br, false));
    g.fillEllipse (c.x - br, c.y - br, br * 2.0f, br * 2.0f);
    g.setColour (over ? accent.withAlpha (0.7f) : juce::Colour (0xff3a2f28));
    g.drawEllipse (c.x - br, c.y - br, br * 2.0f, br * 2.0f, 1.2f);
    g.setColour (juce::Colour (0x10ffffff));
    g.drawEllipse (c.x - br * 0.8f, c.y - br * 0.8f, br * 1.6f, br * 1.6f, 0.8f);

    // puntero
    const float pr = br * 0.80f;
    juce::Point<float> pd (c.x + pr * std::sin (ang), c.y - pr * std::cos (ang));
    g.setColour (accent.withAlpha (0.3f));
    g.fillEllipse (pd.x - 4.5f, pd.y - 4.5f, 9.0f, 9.0f);
    g.setColour (juce::Colours::white);
    g.fillEllipse (pd.x - 2.0f, pd.y - 2.0f, 4.0f, 4.0f);

    // valor
    g.setColour (over ? juce::Colours::white : kText);
    g.setFont (mono (juce::jmax (9.5f, R * 0.25f), true));
    g.drawText (s.getTextFromValue (s.getValue()),
                juce::Rectangle<float> (c.x - br, c.y - br * 0.5f, br * 2.0f, br).toNearestInt(),
                juce::Justification::centred, false);
}

void DrumaticsLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const auto& props = b.getProperties();
    const juce::Colour col = props.contains ("col") ? juce::Colour ((juce::uint32) (juce::int64) props["col"]) : accent;
    const bool on = b.getToggleState();
    auto p = chamfer (r, 6.0f);

    g.setColour (on ? col.withAlpha (0.16f) : juce::Colour (0xff120f0d));
    g.fillPath (p);
    if (down) { g.setColour (col.withAlpha (0.25f)); g.fillPath (p); }
    g.setColour (on ? col : (over ? col.withAlpha (0.6f) : juce::Colour (0xff352b24)));
    g.strokePath (p, juce::PathStrokeType (on ? 1.4f : 1.0f));

    if (props.contains ("col"))
    {
        // LED inferior
        auto led = juce::Rectangle<float> (r.getX() + 10.0f, r.getBottom() - 4.0f, r.getWidth() - 20.0f, 2.0f);
        g.setColour (on ? col : col.withAlpha (0.18f));
        g.fillRect (led);
        if (on) { g.setColour (col.withAlpha (0.25f)); g.fillRect (led.expanded (0.0f, 2.0f)); }
    }
}

void DrumaticsLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool over, bool)
{
    const auto& props = b.getProperties();
    const juce::Colour col = props.contains ("col") ? juce::Colour ((juce::uint32) (juce::int64) props["col"]) : accent;
    const bool on = b.getToggleState();
    auto r = b.getLocalBounds();

    g.setColour (on ? col : (over ? juce::Colours::white : kText.withAlpha (0.75f)));
    if (props.contains ("tag"))
    {
        g.setFont (mono (13.0f, true).withExtraKerningFactor (0.12f));
        g.drawText (b.getButtonText(), r.withTrimmedBottom (r.getHeight() / 2 - 2).withTrimmedTop (4), juce::Justification::centredBottom, false);
        g.setColour ((on ? col : kDim).withAlpha (on ? 0.85f : 0.8f));
        g.setFont (mono (8.5f));
        g.drawText (props["tag"].toString(), r.withTrimmedTop (r.getHeight() / 2 + 1).withTrimmedBottom (6), juce::Justification::centredTop, false);
    }
    else
    {
        g.setFont (mono (12.0f, true).withExtraKerningFactor (0.1f));
        g.drawFittedText (b.getButtonText(), r.reduced (8, 0), juce::Justification::centred, 1, 0.7f);
    }
}

void DrumaticsLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int w, int h)
{
    g.fillAll (kBg1);
    g.setColour (accent.withAlpha (0.5f));
    g.drawRect (0, 0, w, h, 1);
}

void DrumaticsLookAndFeel::drawPopupMenuItem (juce::Graphics& g, const juce::Rectangle<int>& area, bool isSeparator, bool,
                                           bool isHighlighted, bool isTicked, bool, const juce::String& text,
                                           const juce::String&, const juce::Drawable*, const juce::Colour*)
{
    if (isSeparator)
    {
        g.setColour (kDim.withAlpha (0.3f));
        g.fillRect (area.reduced (8, area.getHeight() / 2).withHeight (1));
        return;
    }
    if (isHighlighted) { g.setColour (accent.withAlpha (0.18f)); g.fillRect (area); }
    g.setColour (isTicked ? accent : (isHighlighted ? juce::Colours::white : kText));
    g.setFont (mono (13.0f, isTicked));
    g.drawText ((isTicked ? "> " : "  ") + text, area.reduced (10, 0), juce::Justification::centredLeft, true);
}

void DrumaticsLookAndFeel::drawPopupMenuSectionHeader (juce::Graphics& g, const juce::Rectangle<int>& area, const juce::String& name)
{
    g.setColour (accent.withAlpha (0.8f));
    g.setFont (mono (10.5f, true).withExtraKerningFactor (0.2f));
    g.drawText ("// " + name, area.reduced (10, 0), juce::Justification::bottomLeft, true);
}

juce::Rectangle<int> DrumaticsLookAndFeel::getTooltipBounds (const juce::String& tip, juce::Point<int> pos, juce::Rectangle<int> parent)
{
    const int w = juce::jmin (300, (int) (tip.length() * 7.2f) + 24);
    const int lines = 1 + (int) (tip.length() * 7.2f) / 280;
    const int h = 14 + lines * 15;
    return juce::Rectangle<int> (pos.x > parent.getCentreX() ? pos.x - (w + 12) : pos.x + 18,
                                 pos.y > parent.getCentreY() ? pos.y - (h + 6) : pos.y + 6, w, h)
        .constrainedWithin (parent);
}

void DrumaticsLookAndFeel::drawTooltip (juce::Graphics& g, const juce::String& text, int w, int h)
{
    g.fillAll (juce::Colour (0xf00f0c0b));
    g.setColour (accent);
    g.drawRect (0, 0, w, h, 1);
    g.setColour (kText);
    g.setFont (mono (12.0f));
    g.drawFittedText (text, 10, 6, w - 20, h - 12, juce::Justification::centredLeft, 4);
}


// ============================================================================
//  EmberKnob
// ============================================================================
EmberKnob::EmberKnob (juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& l,
                      const juce::String& h, const juce::String& tip, bool b)
    : state (s), label (l), hint (h), big (b)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    slider.setMouseDragSensitivity (big ? 220 : 180);
    slider.setTooltip (tip);
    addAndMakeVisible (slider);
    rebind (id);
}

void EmberKnob::rebind (const juce::String& id)
{
    attachment.reset();
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, id, slider);
    if (auto* p = state.getParameter (id))
        slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
}

void EmberKnob::resized()
{
    auto r = getLocalBounds();
    r.removeFromBottom (big ? 32 : 26);
    const int d = juce::jmin (r.getWidth(), r.getHeight());
    slider.setBounds (r.withSizeKeepingCentre (d, d));
}

void EmberKnob::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().removeFromBottom (big ? 32 : 26);
    auto* lf = dynamic_cast<DrumaticsLookAndFeel*> (&getLookAndFeel());
    const auto acc = lf != nullptr ? lf->accent : juce::Colours::orange;
    g.setColour (slider.isMouseOverOrDragging() ? acc : kText);
    g.setFont (DrumaticsLookAndFeel::mono (big ? 13.5f : 11.0f, true).withExtraKerningFactor (0.16f));
    g.drawText (label, r.removeFromTop (big ? 17 : 14), juce::Justification::centred, false);
    g.setColour (kDim);
    g.setFont (DrumaticsLookAndFeel::mono (big ? 9.0f : 8.5f));
    g.drawText (hint, r, juce::Justification::centredTop, false);
}

// ============================================================================
//  PadGrid
// ============================================================================
PadGrid::PadGrid (DrumaticsAudioProcessor& p) : proc (p)
{
    for (int i = 0; i < kNumPads; ++i)
    {
        auto& k = tuneKnobs[(size_t) i];
        k.semitoneSnap = true;
        k.getProperties().set ("mini", true);
        k.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        k.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
        k.setMouseDragSensitivity (150);
        k.setPopupDisplayEnabled (true, true, this);
        tuneAttach[(size_t) i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
            proc.apvts, DrumaticsAudioProcessor::padParamId (i, "tune"), k);
        k.setDoubleClickReturnValue (true, 0.0);
        k.onDragStart = [this, i] { selected = i; if (onSelect) onSelect (i); repaint(); };
        k.onValueChange = [this] { repaint(); };
        addAndMakeVisible (k);
    }
    refreshTooltips();
}

void PadGrid::refreshTooltips()
{
    tipStyle = proc.getStyleIndex();
    for (int i = 0; i < kNumPads; ++i)
        tuneKnobs[(size_t) i].setTooltip (juce::String ("TUNE ") + padDef (tipStyle, i).name
            + ": arrastra = semitonos  |  Ctrl/Cmd + arrastra = fino (cents)  |  doble clic = 0");
}

void PadGrid::resized()
{
    for (int i = 0; i < kNumPads; ++i)
    {
        const auto r = padRect (i);
        const float d = juce::jlimit (20.0f, 30.0f, r.getHeight() * 0.40f);
        tuneKnobs[(size_t) i].setBounds (juce::Rectangle<float> (d, d)
            .withPosition (r.getRight() - d - 4.0f, r.getY() + 3.0f).toNearestInt());
    }
}

juce::Rectangle<float> PadGrid::padRect (int i) const
{
    const int cols = 4, rows = 3;
    const float gap = 8.0f;
    const float w = ((float) getWidth() - gap * (cols - 1)) / cols;
    const float h = ((float) getHeight() - gap * (rows - 1)) / rows;
    const int row = rows - 1 - i / cols;            // C1 abajo a la izquierda, como un MPC
    const int col = i % cols;
    return { col * (w + gap), row * (h + gap), w, h };
}

void PadGrid::tick (double t)
{
    now = t;
    if (proc.getStyleIndex() != tipStyle) refreshTooltips();
    for (int i = 0; i < kNumPads; ++i)
    {
        const auto s = proc.getHitSerial (i);
        if (s != seen[(size_t) i]) { seen[(size_t) i] = s; hitTime[(size_t) i] = now; hitVel[(size_t) i] = proc.getHitVelocity (i); }
    }
    repaint();
}

void PadGrid::mouseDown (const juce::MouseEvent& e)
{
    for (int i = 0; i < kNumPads; ++i)
    {
        auto r = padRect (i);
        if (r.contains (e.position))
        {
            const float vel = juce::jmap (e.position.y, r.getBottom(), r.getY(), 0.45f, 1.0f);
            proc.triggerPadFromUI (i, vel);
            selected = i;
            if (onSelect) onSelect (i);
            repaint();
            return;
        }
    }
}

void PadGrid::paint (juce::Graphics& g)
{
    for (int i = 0; i < kNumPads; ++i)
    {
        auto r = padRect (i);
        const double dt = now - hitTime[(size_t) i];
        const bool everHit = hitTime[(size_t) i] > 0.0;
        const float flash = everHit ? (float) std::exp (-dt * 7.0) * (0.4f + 0.6f * hitVel[(size_t) i]) : 0.0f;
        const bool sel = i == selected;
        auto p = chamfer (r, 7.0f);

        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1a1512).interpolatedWith (accent, flash * 0.55f), r.getX(), r.getY(),
                                                 juce::Colour (0xff0c0a09).interpolatedWith (accent, flash * 0.25f), r.getX(), r.getBottom(), false));
        g.fillPath (p);

        // onda de choque
        if (everHit && dt < 0.6)
        {
            g.saveState();
            g.reduceClipRegion (p);
            const float k = (float) (dt / 0.6);
            const float rad = r.getWidth() * (0.08f + 0.9f * std::sqrt (k));
            const auto c = r.getCentre();
            for (int ring = 0; ring < 3; ++ring)
            {
                const float rr = rad * (1.0f - 0.22f * (float) ring);
                g.setColour (accent.withAlpha ((1.0f - k) * (0.65f - 0.18f * (float) ring) * (0.4f + 0.6f * hitVel[(size_t) i])));
                g.drawEllipse (c.x - rr, c.y - rr * 0.62f, rr * 2.0f, rr * 1.24f, 2.2f - 0.6f * (float) ring);
            }
            g.restoreState();
        }

        g.setColour (sel ? accent : accent.withAlpha (0.18f + 0.6f * flash));
        g.strokePath (p, juce::PathStrokeType (sel ? 1.8f : 1.0f));

        // textos
        auto tr = r.reduced (9.0f, 6.0f);
        const int note = kFirstPadNote + i;
        g.setFont (DrumaticsLookAndFeel::mono (9.0f, true));
        g.setColour (sel ? accent : kDim);
        g.drawText (juce::String (noteName (note)) + juce::String (note / 12 - 2), tr.toNearestInt(), juce::Justification::topLeft, false);
        // afinación actual junto a la nota (solo si no está en 0)
        const float tune = proc.apvts.getRawParameterValue (DrumaticsAudioProcessor::padParamId (i, "tune"))->load();
        if (std::abs (tune) >= 0.005f)
        {
            const bool whole = std::abs (tune - std::round (tune)) < 0.005f;
            g.setColour (accent);
            g.setFont (DrumaticsLookAndFeel::mono (8.5f, true));
            g.drawText ((tune > 0 ? "+" : "") + juce::String (tune, whole ? 0 : 2),
                        tr.toNearestInt().withTrimmedTop (11), juce::Justification::topLeft, false);
        }

        g.setFont (DrumaticsLookAndFeel::mono (12.5f, true).withExtraKerningFactor (0.08f));
        g.setColour (juce::Colours::white.interpolatedWith (kText, 1.0f - flash).withAlpha (0.92f));
        g.drawText (padDef (proc.getStyleIndex(), i).name, tr.toNearestInt().withTrimmedBottom (12), juce::Justification::centredBottom, false);
        g.setFont (DrumaticsLookAndFeel::mono (8.0f));
        g.setColour (kDim);
        g.drawText (padDef (proc.getStyleIndex(), i).tag, tr.toNearestInt(), juce::Justification::centredBottom, false);
    }
}

// ============================================================================
//  SeismoView
// ============================================================================
void SeismoView::tick (double t)
{
    now = t;
    proc.copySeismo (data.data(), (int) data.size());
    for (int i = 0; i < kNumPads; ++i)
    {
        const auto s = proc.getHitSerial (i);
        if (s != seen[(size_t) i])
        {
            seen[(size_t) i] = s;
            marks.push_back ({ i, now, proc.getHitVelocity (i) });
        }
    }
    const double span = 1024.0 * 128.0 / 48000.0;
    marks.erase (std::remove_if (marks.begin(), marks.end(), [&] (const Mark& m) { return now - m.t > span; }), marks.end());
    if (marks.size() > 64) marks.erase (marks.begin(), marks.begin() + (long) (marks.size() - 64));
    repaint();
}

void SeismoView::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.fillAll (juce::Colour (0xff0b0908));

    const float penX = r.getWidth() - 34.0f;
    const float cy = r.getCentreY() + 6.0f;
    const float amp = r.getHeight() * 0.40f;
    const int N = (int) data.size();
    const float pxPer = penX / (float) N;
    const double span = (double) N * 128.0 / 48000.0;

    // retícula del papel (avanza con el tiempo)
    const float scroll = (float) std::fmod (now / span * penX, 24.0);
    g.setColour (accent.withAlpha (0.05f));
    for (float x = penX - scroll; x > 0; x -= 24.0f) g.drawVerticalLine ((int) x, 0.0f, r.getHeight());
    for (int i = 1; i < 6; ++i) g.drawHorizontalLine ((int) (r.getHeight() * i / 6.0f), 0.0f, penX);
    g.setColour (accent.withAlpha (0.14f));
    for (float x = penX - (float) std::fmod (now / span * penX, 96.0); x > 0; x -= 96.0f) g.drawVerticalLine ((int) x, 0.0f, r.getHeight());
    g.setColour (accent.withAlpha (0.20f));
    g.drawHorizontalLine ((int) cy, 0.0f, penX);

    // traza: envolvente en dB (relleno espejado) + aguja que oscila con la energía
    float peak = 0.0f;
    for (auto v : data) peak = juce::jmax (peak, v);
    auto norm = [] (float v) { const float x = juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (v, -40.0f) + 40.0f) / 40.0f); return x * x; };
    juce::Path env, needle;
    env.startNewSubPath (0.0f, cy);
    for (int i = 0; i < N; ++i) env.lineTo ((float) i * pxPer, cy - norm (data[(size_t) i]) * amp);
    for (int i = N - 1; i >= 0; --i) env.lineTo ((float) i * pxPer, cy + norm (data[(size_t) i]) * amp * 0.85f);
    env.closeSubPath();
    g.setColour (accent.withAlpha (0.10f)); g.fillPath (env);
    for (int i = 0; i < N; i += 3)
    {
        const float v = norm (data[(size_t) i]);
        const float x = (float) i * pxPer;
        // temblor determinista (se mueve con el papel): depende del valor de la muestra
        const float h = std::sin (data[(size_t) i] * 91731.3f) * 43758.5453f;
        const float wob = 0.35f + 0.65f * (h - std::floor (h));
        const float y = cy - v * amp * ((i / 3) % 2 == 0 ? 1.0f : -0.85f) * wob;
        if (i == 0) needle.startNewSubPath (x, y); else needle.lineTo (x, y);
    }
    g.setColour (accent.withAlpha (0.15f)); g.strokePath (needle, juce::PathStrokeType (4.0f));
    g.setColour (accent.withAlpha (0.90f)); g.strokePath (needle, juce::PathStrokeType (1.1f));

    // marcas de golpes
    g.setFont (DrumaticsLookAndFeel::mono (8.5f, true));
    float lastLabel = 1.0e9f;
    for (int k = (int) marks.size() - 1; k >= 0; --k)
    {
        const auto& m = marks[(size_t) k];
        const float x = penX - (float) ((now - m.t) / span) * penX;
        if (x < 0) continue;
        g.setColour (accent.withAlpha (0.35f + 0.4f * m.vel));
        g.drawVerticalLine ((int) x, 16.0f, 24.0f);
        if (lastLabel - x > 34.0f)
        {
            g.setColour (kText.withAlpha (0.7f));
            g.drawText (juce::String (padDef (proc.getStyleIndex(), m.pad).name).substring (0, 4), juce::Rectangle<int> ((int) x - 20, 4, 40, 11), juce::Justification::centred, false);
            lastLabel = x;
        }
    }

    // pluma
    const float last = data[(size_t) N - 1];
    const float penY = cy - norm (last) * amp;
    g.setColour (kDim.withAlpha (0.6f));
    g.drawLine (penX, cy, r.getRight() - 6.0f, cy - 0.0f, 1.0f);
    g.setColour (accent.withAlpha (0.3f)); g.fillEllipse (penX - 6.0f, penY - 6.0f, 12.0f, 12.0f);
    g.setColour (juce::Colours::white); g.fillEllipse (penX - 2.5f, penY - 2.5f, 5.0f, 5.0f);

    // cabecera
    g.setFont (DrumaticsLookAndFeel::mono (9.5f, true));
    g.setColour (accent.withAlpha (0.8f));
    g.drawText ("RICHTER " + juce::String (juce::jmap (juce::Decibels::gainToDecibels (peak, -60.0f), -60.0f, 0.0f, 0.0f, 9.5f), 1),
                getWidth() - 140, getHeight() - 16, 130, 12, juce::Justification::right);
    g.setColour (kDim);
    g.drawText ("ESCALA 2.7 s  //  dB", 8, getHeight() - 16, 160, 12, juce::Justification::left);

    // líneas de escaneo
    g.setColour (juce::Colour (0x0a000000));
    for (int y = 0; y < getHeight(); y += 3) g.drawHorizontalLine (y, 0.0f, r.getWidth());
}

// ============================================================================
//  StepStrip
// ============================================================================
void StepStrip::paint (juce::Graphics& g)
{
    const int playing = proc.getPlayingPattern();
    const int pIdx = playing >= 0 ? playing : proc.getPatternIndex();
    const auto& pat = kPatterns[pIdx];
    const float inten = playing >= 0 ? proc.getEffectiveIntensity()
                                     : proc.apvts.getRawParameterValue ("intensity")->load();
    const int tier = 1 + (inten >= 0.34f ? 1 : 0) + (inten >= 0.67f ? 1 : 0);
    const int cur = playing >= 0 ? proc.getPlayingStep() : -1;

    const float w = (float) getWidth(), h = (float) getHeight();
    const float cell = w / (float) pat.length;
    for (int s = 0; s < pat.length; ++s)
    {
        int count = 0; float maxV = 0.0f;
        for (int rr = 0; rr < pat.numRows; ++rr)
        {
            const auto info = decodeStep (pat.rows[rr].steps[s]);
            if (info.tier > 0 && info.tier <= tier) { ++count; maxV = juce::jmax (maxV, info.vel); }
        }
        auto c = juce::Rectangle<float> (s * cell + 1.5f, 0.0f, cell - 3.0f, h);
        const bool beat = s % pat.stepsPerBeat == 0;
        g.setColour (juce::Colour (beat ? 0xff1f1915 : 0xff15110f));
        g.fillRect (c);
        if (count > 0)
        {
            const float bh = h * juce::jlimit (0.2f, 1.0f, 0.15f + 0.18f * (float) count) ;
            g.setColour (accent.withAlpha (0.25f + 0.5f * maxV));
            g.fillRect (c.withTrimmedTop (h - bh));
        }
        if (s == cur)
        {
            g.setColour (juce::Colours::white.withAlpha (0.85f));
            g.drawRect (c, 1.5f);
        }
    }
}

// ============================================================================
//  Editor
// ============================================================================
DrumaticsAudioProcessorEditor::DrumaticsAudioProcessorEditor (DrumaticsAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p), pads (p), seismo (p), steps (p)
{
    setLookAndFeel (&lnf);
    auto& s = proc.apvts;

    logo = juce::ImageCache::getFromMemory (BinaryData::valpodelica_logo_png, BinaryData::valpodelica_logo_pngSize);
    if (logo.isValid())
    {
        logoGlow = logo.createCopy().convertedToFormat (juce::Image::ARGB);
        juce::Image::BitmapData bd (logoGlow, juce::Image::BitmapData::readWrite);
        for (int y = 0; y < bd.height; ++y)
            for (int x = 0; x < bd.width; ++x)
                bd.setPixelColour (x, y, lnf.accent.withAlpha (bd.getPixelColour (x, y).getAlpha()));
    }

    for (int i = 0; i < kNumStyles; ++i)
    {
        auto* b = styleButtons.add (new juce::TextButton (kStyles[i].name));
        b->getProperties().set ("col", (juce::int64) lnf.accent.getARGB());
        b->getProperties().set ("tag", kStyles[i].tag);
        b->setTooltip (juce::String (kStyles[i].name) + ": " + kStyles[i].tag + ". Cambia el material, la afinacion y la sala de los 12 pads.");
        b->onClick = [this, i] { if (auto* prm = proc.apvts.getParameter ("style")) prm->setValueNotifyingHost (prm->convertTo0to1 ((float) i)); };
        addAndMakeVisible (b);
    }

    presetButton.onClick = [this] { showPresetMenu(); };
    presetButton.setTooltip ("Navegador de presets de fabrica (27, tres por mundo)");
    prevButton.onClick = [this] { stepPreset (-1); };
    nextButton.onClick = [this] { stepPreset (+1); };
    mutateButton.onClick = [this] { proc.mutate(); };
    mutateButton.setTooltip ("Variacion aleatoria de las macros, la afinacion de algunos pads y a veces el patron");
    patternButton.onClick = [this] { showPatternMenu(); };
    patternButton.setTooltip ("Patron del OSTINATO. Tambien: mantener C3-A3 en el teclado toca el patron 1-10");
    playButton.setClickingTogglesState (true);
    playButton.setTooltip ("Reproduce el patron en loop (sincronizado al DAW si esta corriendo)");
    playButton.onClick = [this] { proc.setLatch (playButton.getToggleState()); };
    for (auto* c : { (juce::Component*) &presetButton, (juce::Component*) &prevButton, (juce::Component*) &nextButton,
                     (juce::Component*) &mutateButton, (juce::Component*) &patternButton, (juce::Component*) &playButton })
        addAndMakeVisible (c);

    pads.onSelect = [this] (int i) { selectPad (i); };
    addAndMakeVisible (pads);
    addAndMakeVisible (seismo);
    addAndMakeVisible (steps);

    auto mk = [&] (const juce::String& id, const char* l, const char* h, const char* tip, bool big)
    {
        auto k = std::make_unique<EmberKnob> (s, id, l, h, tip, big);
        addAndMakeVisible (*k);
        return k;
    };
    kSize     = mk ("size",     "SIZE",     "TAMANO / AFINACION", "Tamano de los tambores: grave y largo a la derecha, chico y seco a la izquierda.", true);
    kPower    = mk ("power",    "POWER",    "GOLPE + DRIVE",      "Transiente y saturacion de bus. Mas golpe en la mezcla.", true);
    kEnsemble = mk ("ensemble", "ENSEMBLE", "1-8 MUSICOS",        "Cuantos musicos tocan cada golpe: desfase humano, desafinacion y paneo. El sonido 'ejercito de taikos'.", true);
    kDistance = mk ("distance", "DISTANCE", "CERCA / LEJOS",      "Cerca = seco y brillante. Lejos = pre-delay, menos directo, mas sala y mas oscuro.", true);
    kTension  = mk ("tension",  "TENSION",  "PITCH DROP / METAL", "Profundidad de la caida de pitch del parche y tension de los metales.", true);
    kTone     = mk ("tone",     "TONE",     "BRILLO",             "Filtro paso bajo del kit y brillo del ruido de los parches.", true);

    kGrit  = mk ("grit",  "GRIT",  "LO-FI",      "Bitcrush + reduccion de muestreo: textura sucia para hibrido / industrial.", false);
    kSub   = mk ("sub",   "SUB",   "CAPA SUB",   "Capa sinusoidal grave bajo impactos, boom y tambores graves.", false);
    kTail  = mk ("tail",  "TAIL",  "DECAY",      "Largo de todas las colas (parche, metales, ruido).", false);
    kWidth = mk ("width", "WIDTH", "ESTEREO",    "Apertura estereo: paneo del kit, del ensemble y M/S.", false);

    kHall   = mk ("hall",   "HALL",   "SALA",      "Reverb de sala grande. Su tamano y color dependen del mundo elegido.", false);
    kGlue   = mk ("glue",   "GLUE",   "BUS COMP",  "Compresor de bus: pega el kit y lo hace sonar mas grande.", false);
    kVolume = mk ("volume", "VOLUME", "OUTPUT",    "Volumen de salida (con limitador).", false);
    kIntensity = mk ("intensity", "INTENSIDAD", "CAPAS 1-3", "Capas del patron: L1 base, L2 relleno, L3 todo (redobles, metales, impactos). El mod wheel suma.", false);

    const int sel = pads.selected;
    kPadTune  = mk (DrumaticsAudioProcessor::padParamId (sel, "tune"),  "TUNE",  "SEMITONOS", "Afinacion del pad seleccionado: arrastra = semitonos, Ctrl/Cmd + arrastra = fino (cents), doble clic = 0.", false);
    kPadTune->slider.semitoneSnap = true;
    kPadDecay = mk (DrumaticsAudioProcessor::padParamId (sel, "decay"), "DECAY", "x0.25-x4",  "Largo del pad seleccionado.", false);
    kPadLevel = mk (DrumaticsAudioProcessor::padParamId (sel, "level"), "LEVEL", "dB",        "Volumen del pad seleccionado.", false);
    kPadPan   = mk (DrumaticsAudioProcessor::padParamId (sel, "pan"),   "PAN",   "L / R",     "Paneo del pad seleccionado.", false);

    setSize (1000, 736);
    startTimerHz (30);
}

DrumaticsAudioProcessorEditor::~DrumaticsAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void DrumaticsAudioProcessorEditor::selectPad (int pad)
{
    kPadTune->rebind  (DrumaticsAudioProcessor::padParamId (pad, "tune"));
    kPadDecay->rebind (DrumaticsAudioProcessor::padParamId (pad, "decay"));
    kPadLevel->rebind (DrumaticsAudioProcessor::padParamId (pad, "level"));
    kPadPan->rebind   (DrumaticsAudioProcessor::padParamId (pad, "pan"));
    repaint (rPadEdit);
}

void DrumaticsAudioProcessorEditor::timerCallback()
{
    clock += 1.0 / 30.0;
    const int st = proc.getStyleIndex();
    if (st != shownStyle)
    {
        shownStyle = st;
        for (int i = 0; i < styleButtons.size(); ++i)
            styleButtons[i]->setToggleState (i == st, juce::dontSendNotification);
        repaint();   // los nombres de los pads cambian con el kit del mundo
    }

    const int idx = proc.getCurrentProgram();
    const auto txt = juce::String (idx + 1).paddedLeft ('0', 2) + "/" + juce::String (kNumPresets) + "   "
                     + proc.getPresetDisplayName().toUpperCase();
    if (presetButton.getButtonText() != txt) presetButton.setButtonText (txt);

    const int pIdx = proc.getPatternIndex();
    const auto pt = juce::String (pIdx + 1) + ". " + kPatterns[pIdx].name;
    if (patternButton.getButtonText() != pt) patternButton.setButtonText (pt);
    const bool latch = proc.apvts.getRawParameterValue ("latch")->load() > 0.5f;
    if (playButton.getToggleState() != latch) playButton.setToggleState (latch, juce::dontSendNotification);
    const auto pl = proc.getPlayingPattern() >= 0 ? juce::String ("STOP") : juce::String ("PLAY");
    if (playButton.getButtonText() != pl) playButton.setButtonText (pl);

    pads.tick (clock);
    seismo.tick (clock);
    steps.repaint();
    meter = juce::jmax (proc.getOutputLevel(), meter * 0.85f);
    repaint (rMaster);
    repaint (rHeader.withTrimmedRight (rHeader.getWidth() - 104));
    repaint (rHeader.withTrimmedLeft (rHeader.getWidth() - 40));
}

void DrumaticsAudioProcessorEditor::stepPreset (int delta)
{
    proc.loadPreset ((proc.getCurrentProgram() + delta + kNumPresets) % kNumPresets);
}

void DrumaticsAudioProcessorEditor::showPresetMenu()
{
    juce::PopupMenu m;
    m.setLookAndFeel (&lnf);
    for (int s = 0; s < kNumStyles; ++s)
    {
        m.addSectionHeader (kStyles[s].name);
        for (int i = 0; i < kNumPresets; ++i)
            if (kPresets[i].style == s)
                m.addItem (i + 1, kPresets[i].name, true, i == proc.getCurrentProgram());
    }
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&presetButton).withMinimumWidth (presetButton.getWidth()),
                     [this] (int r) { if (r > 0) proc.loadPreset (r - 1); });
}

void DrumaticsAudioProcessorEditor::showPatternMenu()
{
    juce::PopupMenu m;
    m.setLookAndFeel (&lnf);
    m.addSectionHeader ("OSTINATO  (TECLAS C3-A3)");
    for (int i = 0; i < kNumPatterns; ++i)
        m.addItem (i + 1, juce::String (i + 1) + ". " + kPatterns[i].name + "   " + kPatterns[i].tag, true, i == proc.getPatternIndex());
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&patternButton).withMinimumWidth (patternButton.getWidth()),
                     [this] (int r)
                     {
                         if (r > 0)
                             if (auto* prm = proc.apvts.getParameter ("pattern"))
                                 prm->setValueNotifyingHost (prm->convertTo0to1 ((float) (r - 1)));
                     });
}

void DrumaticsAudioProcessorEditor::paint (juce::Graphics& g)
{
    const auto acc = lnf.accent;
    auto b = getLocalBounds().toFloat();

    // fondo: carbón con brasa desde abajo
    g.setGradientFill (juce::ColourGradient (kBg1, 0, 0, kBg0, 0, b.getHeight(), false));
    g.fillAll();
    {
        juce::ColourGradient glow (acc.withAlpha (0.10f), b.getCentreX(), b.getHeight(),
                                   acc.withAlpha (0.0f), b.getCentreX(), b.getHeight() * 0.35f, true);
        g.setGradientFill (glow);
        g.fillRect (b);
        juce::ColourGradient top (acc.withAlpha (0.08f), b.getCentreX(), 0.0f,
                                  acc.withAlpha (0.0f), b.getCentreX(), b.getHeight() * 0.3f, true);
        g.setGradientFill (top);
        g.fillRect (b);
    }
    g.setColour (juce::Colour (0x06ffffff));
    for (int x = 0; x < getWidth(); x += 24) g.drawVerticalLine (x, 0.0f, b.getHeight());
    for (int y = 0; y < getHeight(); y += 24) g.drawHorizontalLine (y, 0.0f, b.getWidth());

    // cabecera
    {
        auto h = rHeader;
        g.setColour (acc.withAlpha (0.35f));
        g.drawHorizontalLine (h.getBottom(), 20.0f, (float) getWidth() - 20.0f);
        g.setColour (acc);
        g.fillRect ((float) h.getX(), (float) h.getBottom() - 1.0f, 120.0f, 2.0f);

        // logo con aire: 70 px y margen propio a los lados
        auto logoArea = juce::Rectangle<float> (70.0f, 70.0f).withCentre ({ (float) h.getX() + 42.0f, (float) h.getCentreY() });
        if (logo.isValid())
        {
            const float pulse = juce::jlimit (0.0f, 1.0f, meter * 1.8f);
            for (int i = 3; i >= 1; --i)
            {
                g.setOpacity (0.16f + 0.14f * pulse);
                g.drawImage (logoGlow, logoArea.expanded ((float) i * 1.4f), juce::RectanglePlacement::centred);
            }
            g.setOpacity (1.0f);
            g.drawImage (logo, logoArea, juce::RectanglePlacement::centred);
        }
        // separador vertical entre logo y nombre
        g.setColour (acc.withAlpha (0.25f));
        g.drawVerticalLine (h.getX() + 98, (float) h.getY() + 14.0f, (float) h.getBottom() - 12.0f);

        auto text = h.withTrimmedLeft (114).withWidth (420).reduced (0, 10);
        g.setFont (mono (10.0f, true).withExtraKerningFactor (0.55f));
        g.setColour (kDim);
        g.drawText ("VALPODELICA MUSIC", text.removeFromTop (14).translated (2, 0), juce::Justification::centredLeft);
        const juce::String nm ("DRUMATICS");
        auto fMain = mono (30.0f, true).withExtraKerningFactor (0.18f);
        const int wMain = juce::roundToInt (juce::GlyphArrangement::getStringWidth (fMain, nm)) + 4;
        auto titleRow = text.removeFromTop (34);
        g.setFont (fMain);
        glowText (g, nm, titleRow.withWidth (wMain + 10), juce::Justification::centredLeft, juce::Colours::white, 1.0f);
        // rayo
        {
            const float x0 = (float) titleRow.getX() + (float) wMain + 8.0f, y0 = (float) titleRow.getY() + 3.0f;
            juce::Path bolt;
            bolt.startNewSubPath (x0 + 10, y0);
            bolt.lineTo (x0 + 2, y0 + 15); bolt.lineTo (x0 + 9, y0 + 15); bolt.lineTo (x0 + 4, y0 + 28);
            bolt.lineTo (x0 + 17, y0 + 11); bolt.lineTo (x0 + 10, y0 + 11); bolt.lineTo (x0 + 15, y0);
            bolt.closeSubPath();
            g.setColour (acc.withAlpha (0.25f)); g.strokePath (bolt, juce::PathStrokeType (4.0f));
            g.setColour (acc); g.fillPath (bolt);
        }
        g.setFont (mono (9.0f));
        g.setColour (kDim);
        g.drawText ("CINEMATIC & WORLD PERCUSSION  //  v1.2", text.translated (2, 0), juce::Justification::centredLeft);

        const float led = juce::jlimit (0.0f, 1.0f, meter * 2.0f);
        auto ledR = juce::Rectangle<float> (12.0f, 12.0f).withCentre ({ (float) rHeader.getRight() - 18.0f, (float) rHeader.getCentreY() + 2.0f });
        g.setColour (acc.withAlpha (0.15f + 0.3f * led)); g.fillEllipse (ledR.expanded (4.0f));
        g.setColour (acc.withAlpha (0.3f + 0.7f * led)); g.fillEllipse (ledR);
    }

    drawPanel (g, rPads,    "PADS  C1-B1", "KIT.12", acc);
    drawPanel (g, rSeismo,  "SISMOGRAFO", "SYS.01", acc);
    drawPanel (g, rOst,     "OSTINATO", "SEQ", acc);
    drawPanel (g, rCore,    "CORE  MACROS", "CTL.A", acc);
    drawPanel (g, rPadEdit, juce::String ("PAD ") + juce::String (pads.selected + 1).paddedLeft ('0', 2) + "  " + padDef (proc.getStyleIndex(), pads.selected).name, "EDIT", acc);
    drawPanel (g, rChar,    "CHARACTER", "CTL.B", acc);
    drawPanel (g, rFx,      "FX RACK", "CTL.C", acc);
    drawPanel (g, rMaster,  "MASTER", "OUT", acc);

    // hint del ostinato
    g.setFont (mono (8.5f));
    g.setColour (kDim);
    g.drawText ("C3-A3 = PATRON 1-10 MIENTRAS SE MANTIENE  //  MOD WHEEL = +INTENSIDAD",
                rOst.getX() + 16, rOst.getBottom() - 20, rOst.getWidth() - 140, 12, juce::Justification::left);

    // vúmetro
    {
        auto m = meterArea.toFloat();
        g.setColour (juce::Colour (0xff0a0807)); g.fillRect (m);
        const int segs = 14;
        const float sh = m.getHeight() / segs;
        const float db = juce::Decibels::gainToDecibels (meter, -48.0f);
        const float lit = juce::jmap (db, -48.0f, 0.0f, 0.0f, (float) segs);
        for (int i = 0; i < segs; ++i)
        {
            auto seg = juce::Rectangle<float> (m.getX() + 1.0f, m.getBottom() - (i + 1) * sh + 1.0f, m.getWidth() - 2.0f, sh - 2.0f);
            const juce::Colour c = i >= 12 ? juce::Colour (0xffff2a2a) : i >= 9 ? juce::Colour (0xffffc04a) : acc;
            g.setColour ((float) i < lit ? c : c.withAlpha (0.10f));
            g.fillRect (seg);
        }
    }

    // lectura del master
    {
        auto rd = rMaster.reduced (14, 0).withTrimmedTop (30).withTrimmedBottom (16);
        rd.removeFromRight (26);
        rd.removeFromLeft (128);
        g.setColour (juce::Colour (0xff0a0807));
        g.fillRect (rd.toFloat());
        g.setColour (acc.withAlpha (0.25f));
        g.drawRect (rd.toFloat(), 1.0f);
        const int pl = proc.getPlayingPattern();
        const juce::String lines[][2] = {
            { "MUNDO",  kStyles[proc.getStyleIndex()].name },
            { "SEQ",    pl >= 0 ? juce::String ("> ") + juce::String (pl + 1) + " / " + juce::String (kPatterns[pl].length) + " PASOS" : juce::String ("--") },
            { "CAPA",   "L" + juce::String (1 + (proc.getEffectiveIntensity() >= 0.34f ? 1 : 0) + (proc.getEffectiveIntensity() >= 0.67f ? 1 : 0)) },
            { "VOCES",  juce::String (proc.getActiveVoices()) + "/128" },
        };
        auto lr = rd.reduced (8, 6);
        const int lh = lr.getHeight() / 4;
        for (auto& ln : lines)
        {
            auto row = lr.removeFromTop (lh);
            g.setFont (mono (9.0f, true));
            g.setColour (kDim);
            g.drawText (ln[0], row, juce::Justification::centredLeft);
            g.setColour (acc);
            g.drawText (ln[1], row, juce::Justification::centredRight);
        }
    }

    // pie
    g.setFont (mono (9.0f));
    g.setColour (kDim.withAlpha (0.7f));
    g.drawText ("VALPODELICA MUSIC   //   12 PADS SINTETIZADOS   //   9 MUNDOS   //   10 OSTINATOS   //   27 PRESETS",
                getLocalBounds().removeFromBottom (18), juce::Justification::centred);
}

void DrumaticsAudioProcessorEditor::resized()
{
    rHeader  = { 20, 6, 960, 82 };
    rStyles  = { 20, 96, 960, 42 };
    rPads    = { 20, 148, 400, 252 };
    rSeismo  = { 432, 148, 548, 138 };
    rOst     = { 432, 296, 548, 104 };
    rCore    = { 20, 412, 620, 152 };
    rPadEdit = { 652, 412, 328, 152 };
    rChar    = { 20, 576, 400, 138 };
    rFx      = { 432, 576, 236, 138 };
    rMaster  = { 680, 576, 300, 138 };

    // cabecera
    auto h = rHeader.withTrimmedLeft (520).withTrimmedRight (40).withSizeKeepingCentre (rHeader.getWidth() - 560, 36);
    prevButton.setBounds (h.removeFromLeft (34));
    h.removeFromLeft (6);
    mutateButton.setBounds (h.removeFromRight (86));
    h.removeFromRight (6);
    nextButton.setBounds (h.removeFromRight (34));
    h.removeFromRight (6);
    presetButton.setBounds (h);

    // mundos
    {
        auto r = rStyles;
        const int w = r.getWidth() / kNumStyles;
        for (int i = 0; i < styleButtons.size(); ++i)
            styleButtons[i]->setBounds (r.removeFromLeft (w).reduced (3, 0));
    }

    pads.setBounds (rPads.reduced (14, 0).withTrimmedTop (24).withTrimmedBottom (14));
    seismo.setBounds (rSeismo.reduced (12, 0).withTrimmedTop (22).withTrimmedBottom (10));

    // ostinato
    {
        auto r = rOst.reduced (14, 0).withTrimmedTop (24).withTrimmedBottom (8);
        auto knob = r.removeFromRight (96);
        kIntensity->setBounds (knob.withTrimmedTop (-10));
        r.removeFromRight (8);
        auto top = r.removeFromTop (26);
        playButton.setBounds (top.removeFromLeft (70));
        top.removeFromLeft (8);
        patternButton.setBounds (top);
        r.removeFromTop (8);
        steps.setBounds (r.removeFromTop (22));
    }

    auto row = [] (juce::Rectangle<int> area, std::initializer_list<EmberKnob*> ks)
    {
        const int w = area.getWidth() / (int) ks.size();
        for (auto* k : ks) k->setBounds (area.removeFromLeft (w));
    };
    row (rCore.reduced (10, 0).withTrimmedTop (24).withTrimmedBottom (8), { kSize.get(), kPower.get(), kEnsemble.get(), kDistance.get(), kTension.get(), kTone.get() });
    row (rPadEdit.reduced (10, 0).withTrimmedTop (34).withTrimmedBottom (20), { kPadTune.get(), kPadDecay.get(), kPadLevel.get(), kPadPan.get() });
    row (rChar.reduced (10, 0).withTrimmedTop (24).withTrimmedBottom (8), { kGrit.get(), kSub.get(), kTail.get(), kWidth.get() });
    row (rFx.reduced (10, 0).withTrimmedTop (24).withTrimmedBottom (8), { kHall.get(), kGlue.get() });
    {
        auto r = rMaster.reduced (14, 0).withTrimmedTop (24).withTrimmedBottom (10);
        meterArea = r.removeFromRight (16);
        r.removeFromRight (10);
        kVolume->setBounds (r.removeFromLeft (120));
    }
}

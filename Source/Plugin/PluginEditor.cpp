#include "PluginEditor.h"

namespace
{
const juce::Colour bgObsidian   (0xff070811);
const juce::Colour panelBg      (0xff0e1020);
const juce::Colour panelInner   (0xff13162b);
const juce::Colour primaryBlue  (0xff1e6bff);
const juce::Colour brightBlue   (0xff4d96ff);
const juce::Colour neonPurple   (0xffa838ff);
const juce::Colour brightPurple (0xffcc66ff);
const juce::Colour textWhite    (0xffedf1ff);
const juce::Colour textMuted    (0xff8e98b8);
const juce::Colour borderMetal  (0xff2c3658);
const juce::Colour okGreen      (0xff2ce69b);

const float transStart = -0.87f, transEnd = 1.31f;

juce::Font bold (float h) { return juce::Font (juce::FontOptions (h, juce::Font::bold)); }

void drawTextCentered (juce::Graphics& g, const juce::String& s, float cx, float cy, float h,
                       juce::Colour c = textWhite, float width = 260.0f)
{
    g.setColour (c);
    g.setFont (bold (h));
    g.drawText (s, juce::Rectangle<float> (width, h + 6.0f).withCentre ({ cx, cy }),
                juce::Justification::centred, false);
}

void drawCyberBox (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title,
                   juce::Colour accent = primaryBlue)
{
    juce::ColourGradient bg (panelInner, r.getX(), r.getY(), panelBg, r.getX(), r.getBottom(), false);
    g.setGradientFill (bg);
    g.fillRoundedRectangle (r, 10.0f);
    g.setColour (accent.withAlpha (0.20f));
    g.drawRoundedRectangle (r.expanded (0.5f), 10.0f, 2.5f);
    g.setColour (borderMetal.interpolatedWith (accent, 0.55f));
    g.drawRoundedRectangle (r, 10.0f, 1.2f);

    if (title.isNotEmpty())
    {
        g.setColour (textWhite.withAlpha (0.90f));
        g.setFont (bold (12.0f));
        g.drawText (title, (int) r.getX() + 14, (int) r.getY() + 8, (int) r.getWidth() - 28, 18,
                    juce::Justification::centredLeft);
    }
}
} // namespace

CyberLook::CyberLook()
{
    setColour (juce::TextButton::textColourOffId, textWhite);
    setColour (juce::TextButton::textColourOnId, textWhite);
}

void CyberLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                  float start, float end, juce::Slider& s)
{
    const auto area = juce::Rectangle<int> (x, y, w, h).toFloat();
    const auto c = area.getCentre();
    const float r = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f - 4.0f;
    const float angle = start + pos * (end - start);
    const bool isSelector = s.getName() == "translation";
    const bool isMix = s.getName() == "mix";
    const juce::Colour accent = isMix ? brightBlue : neonPurple;

    auto arc = [&] (float a, float b, juce::Colour col, float stroke)
    {
        juce::Path p;
        p.addCentredArc (c.x, c.y, r, r, 0.0f, a, b, true);
        g.setColour (col);
        g.strokePath (p, juce::PathStrokeType (stroke, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    };

    arc (start, end, juce::Colour (0xff252b47), 4.5f);
    if (! isSelector && angle > start)
    {
        arc (start, angle, accent.withAlpha (0.28f), 8.0f);
        arc (start, angle, accent, 4.5f);
    }
    else if (isSelector)
    {
        arc (start, end, primaryBlue.withAlpha (0.75f), 4.0f);
    }

    const float body = r * 0.74f;
    g.setColour (bgObsidian);
    g.fillEllipse (c.x - body - 2.0f, c.y - body - 2.0f, (body + 2.0f) * 2.0f, (body + 2.0f) * 2.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff47537a), c.x - body, c.y - body,
                                             juce::Colour (0xff121629), c.x + body, c.y + body, false));
    g.fillEllipse (c.x - body, c.y - body, body * 2.0f, body * 2.0f);
    g.setColour (borderMetal.interpolatedWith (accent, 0.45f));
    g.drawEllipse (c.x - body, c.y - body, body * 2.0f, body * 2.0f, 1.2f);

    juce::Path pointer;
    pointer.addRoundedRectangle (-2.0f, -body + 4.0f, 4.0f, body * 0.42f, 2.0f);
    g.setColour (isSelector ? textWhite : accent.brighter (0.2f));
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (c.x, c.y));
}

void CyberLook::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool, bool)
{
    const auto a = b.getLocalBounds().toFloat().reduced (1.5f);
    const bool on = b.getToggleState();
    const juce::String id = b.getComponentID();

    if (id == "align")
    {
        const float r = a.getHeight() * 0.48f;
        g.setColour (on ? primaryBlue.withAlpha (0.28f) : juce::Colour (0xff14182c));
        g.fillRoundedRectangle (a, r);
        g.setColour (on ? brightBlue : borderMetal);
        g.drawRoundedRectangle (a, r, on ? 1.8f : 1.2f);
        drawTextCentered (g, on ? "ALINEAR RETARDO L/R: ON" : "ALINEAR RETARDO L/R: OFF",
                          a.getCentreX(), a.getCentreY(), 11.5f, on ? textWhite : textMuted, a.getWidth() - 10);
        return;
    }

    if (id == "headroom")
    {
        const float r = a.getHeight() * 0.48f;
        g.setColour (on ? primaryBlue.withAlpha (0.22f) : juce::Colour (0xff14182c));
        g.fillRoundedRectangle (a, r);
        g.setColour (on ? brightBlue : borderMetal);
        g.drawRoundedRectangle (a, r, 1.2f);
        g.setColour (on ? brightBlue : juce::Colour (0xff2b3352));
        g.fillEllipse (a.getX() + 7.0f, a.getCentreY() - 5.5f, 11.0f, 11.0f);
        drawTextCentered (g, on ? "SAFE HEADROOM: ON" : "SAFE HEADROOM: OFF",
                          a.getCentreX() + 8.0f, a.getCentreY(), 10.5f, textWhite, a.getWidth() - 22);
        return;
    }

    const float r = a.getHeight() * 0.48f;
    g.setColour (on ? primaryBlue.withAlpha (0.30f) : juce::Colour (0xff14182c));
    g.fillRoundedRectangle (a, r);
    g.setColour (on ? brightBlue : borderMetal);
    g.drawRoundedRectangle (a, r, 1.2f);
    drawTextCentered (g, b.getButtonText(), a.getCentreX(), a.getCentreY(), 10.5f,
                      on ? textWhite : textMuted, a.getWidth() - 8);
}

void CyberLook::drawButtonBackground (juce::Graphics& g, juce::Button& b,
                                      const juce::Colour&, bool isHighlighted, bool isDown)
{
    const auto a = b.getLocalBounds().toFloat().reduced (1.5f);
    const float r = a.getHeight() * 0.48f;
    const bool isPurple = b.getProperties().getWithDefault ("cyberPurple", false);
    const bool toggled  = b.getToggleState();
    const juce::Colour accent = isPurple ? neonPurple : primaryBlue;
    const juce::Colour hi     = isPurple ? brightPurple : brightBlue;

    juce::Colour top = toggled ? accent.withAlpha (0.44f) : juce::Colour (0xff181d38);
    juce::Colour bot = toggled ? accent.withAlpha (0.20f) : juce::Colour (0xff0e1124);
    if (isDown) top = accent.withAlpha (0.58f);
    else if (isHighlighted) top = top.brighter (0.14f);

    g.setGradientFill (juce::ColourGradient (top, a.getX(), a.getY(), bot, a.getX(), a.getBottom(), false));
    g.fillRoundedRectangle (a, r);

    if (toggled || isHighlighted)
    {
        g.setColour (accent.withAlpha (toggled ? 0.30f : 0.14f));
        g.drawRoundedRectangle (a.expanded (0.8f), r, 2.8f);
    }
    g.setColour (toggled ? hi : accent.withAlpha (0.85f));
    g.drawRoundedRectangle (a, r, toggled ? 1.8f : 1.2f);
}

void CyberLook::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    g.setFont (bold (juce::jlimit (10.5f, 13.0f, b.getHeight() * 0.40f)));
    g.setColour (b.isEnabled() ? textWhite : textMuted);
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (8, 2),
                      juce::Justification::centred, 1);
}

PhaseSwitch::PhaseSwitch (juce::RangedAudioParameter& p)
    : attachment (p, [this] (float v) { index = juce::roundToInt (v); repaint(); })
{
    attachment.sendInitialUpdate();
}

void PhaseSwitch::paint (juce::Graphics& g)
{
    const auto a = getLocalBounds().toFloat();
    const float slotW = 24.0f, slotX = a.getX() + 4.0f, slotY = 6.0f, slotH = a.getHeight() - 12.0f;
    g.setColour (bgObsidian);
    g.fillRoundedRectangle (slotX, slotY, slotW, slotH, 12.0f);
    g.setColour (primaryBlue.withAlpha (0.6f));
    g.drawRoundedRectangle (slotX, slotY, slotW, slotH, 12.0f, 1.2f);

    const float cy = slotY + 14.0f + index * ((slotH - 28.0f) * 0.5f);
    g.setColour (brightBlue.withAlpha (0.35f));
    g.fillEllipse (slotX + slotW * 0.5f - 10.0f, cy - 10.0f, 20.0f, 20.0f);
    g.setColour (brightBlue);
    g.fillEllipse (slotX + slotW * 0.5f - 6.5f, cy - 6.5f, 13.0f, 13.0f);

    static const char* names[3] = { "ZERO LATENCY", "MIXED PHASE", "LINEAR PHASE" };
    for (int i = 0; i < 3; ++i)
    {
        const float ly = slotY + 14.0f + i * ((slotH - 28.0f) * 0.5f);
        g.setColour (i == index ? textWhite : textMuted);
        g.setFont (bold (10.5f));
        g.drawText (names[i], (int) (slotX + slotW + 10.0f), (int) (ly - 8.0f),
                    (int) (a.getWidth() - slotW - 14.0f), 16, juce::Justification::centredLeft);
    }
}

void PhaseSwitch::mouseDown (const juce::MouseEvent& e)
{
    const int i = juce::jlimit (0, 2, (int) (e.position.y / (getHeight() / 3.0f)));
    attachment.setValueAsCompleteGesture ((float) i);
}

CyberCanvas::CyberCanvas (CyberRoomProcessor& p) : processor (p)
{
    auto setupKnob = [this] (juce::Slider& s, const char* id, const char* name,
                             juce::Rectangle<int> bounds, float start = -2.35f, float end = 2.35f)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.setRotaryParameters (start, end, true);
        s.setName (name);
        s.setBounds (bounds);
        addAndMakeVisible (s);
        sliderLinks.push_back (std::make_unique<SA> (processor.apvts, id, s));
    };

    // Voicing knobs
    setupKnob (bass, "bass", "bass", { 34, 214, 86, 86 });
    setupKnob (mid,  "mid",  "mid",  { 132, 214, 86, 86 });
    setupKnob (air,  "air",  "air",  { 230, 214, 86, 86 });

    // Translation Check
    setupKnob (translation, "translation", "translation", { 36, 402, 82, 82 }, transStart, transEnd);

    // Dry/Wet
    setupKnob (mix, "mix", "mix", { 222, 540, 82, 82 });

    // Phase Mode
    phase = std::make_unique<PhaseSwitch> (*processor.apvts.getParameter ("phase"));
    phase->setBounds (186, 396, 134, 96);
    addAndMakeVisible (*phase);

    // Toggles
    auto setupToggle = [this] (juce::ToggleButton& b, const char* id, const char* compId,
                               const char* text, juce::Rectangle<int> bounds)
    {
        b.setComponentID (compId);
        b.setButtonText (text);
        b.setBounds (bounds);
        addAndMakeVisible (b);
        buttonLinks.push_back (std::make_unique<BA> (processor.apvts, id, b));
    };
    setupToggle (align, "align", "align", "ALINEAR RETARDO L/R", { 34, 560, 152, 34 });
    setupToggle (safe,  "safe",  "headroom", "SAFE HEADROOM",    { 24, 666, 156, 32 });
    setupToggle (mono,  "mono",  "mono", "MONO",                 { 188, 666, 62, 32 });
    setupToggle (swap,  "swap",  "swap", "L/R SWAP",             { 256, 666, 76, 32 });

    // Botones de modo Monitores / Auriculares
    modeHeadphones.getProperties().set ("cyberPurple", true);
    modeMonitors.setBounds (338, 100, 290, 38);
    modeHeadphones.setBounds (644, 100, 290, 38);
    modeMonitors.onClick = [this]
    {
        if (auto* param = processor.apvts.getParameter ("mode"))
            param->setValueNotifyingHost (0.0f);
        updateModeButtons();
    };
    modeHeadphones.onClick = [this]
    {
        if (auto* param = processor.apvts.getParameter ("mode"))
            param->setValueNotifyingHost (1.0f);
        updateModeButtons();
    };
    addAndMakeVisible (modeMonitors);
    addAndMakeVisible (modeHeadphones);

    // Top bar buttons
    load.setBounds (976, 22, 148, 38);
    load.onClick = [this] { chooseProfile(); };
    addAndMakeVisible (load);

    bypass.setClickingTogglesState (true);
    bypass.getProperties().set ("cyberPurple", true);
    bypass.setBounds (1138, 22, 114, 38);
    addAndMakeVisible (bypass);
    buttonLinks.push_back (std::make_unique<BA> (processor.apvts, "bypass", bypass));

    updateModeButtons();
    setSize (1280, 720);
    startTimerHz (30);
}

void CyberCanvas::updateModeButtons()
{
    const bool hp = processor.apvts.getRawParameterValue ("mode")->load() > 0.5f;
    modeMonitors.setToggleState (! hp, juce::dontSendNotification);
    modeHeadphones.setToggleState (hp, juce::dontSendNotification);
}

void CyberCanvas::chooseProfile()
{
    chooser = std::make_unique<juce::FileChooser> ("Cargar perfil de medicion (.cybercal)",
                                                   juce::File(), "*.cybercal;*.txt");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [this] (const juce::FileChooser& fc)
        {
            const auto f = fc.getResult();
            if (! f.existsAsFile()) return;
            const bool ok = processor.loadProfile (f);
            message = ok ? ("Cargado: " + f.getFileName())
                         : juce::String ("Archivo no valido.");
            updateModeButtons();
            repaint();
        });
}

void CyberCanvas::drawGraph (juce::Graphics& g, const CyberRoomProcessor::Curves& c)
{
    const juce::Rectangle<float> box (346.0f, 152.0f, 706.0f, 546.0f);
    drawCyberBox (g, box, "RESPUESTA EN FRECUENCIA (Correccion L / R)", primaryBlue);

    // Leyenda superior
    const struct { const char* txt; juce::Colour col; } leg[] = {
        { "Medido L", brightPurple },
        { "Medido R", brightBlue },
        { "Correccion L", brightPurple.withAlpha (0.75f) },
        { "Correccion R", brightBlue.withAlpha (0.75f) },
        { "Objetivo", textWhite }
    };
    float lx = box.getX() + 16.0f;
    g.setFont (bold (10.5f));
    for (const auto& item : leg)
    {
        g.setColour (item.col);
        g.fillEllipse (lx, box.getY() + 34.0f, 8.0f, 8.0f);
        g.setColour (textWhite.withAlpha (0.85f));
        g.drawText (item.txt, (int) (lx + 11.0f), (int) (box.getY() + 30.0f), 96, 16, juce::Justification::centredLeft);
        lx += 96.0f;
    }

    // Pill de estado: latencia, retardo L/R y headroom
    const juce::Rectangle<float> infoPill (box.getX() + 16.0f, box.getY() + 54.0f, box.getWidth() - 32.0f, 24.0f);
    g.setColour (bgObsidian.withAlpha (0.88f));
    g.fillRoundedRectangle (infoPill, 6.0f);
    g.setColour (borderMetal.withAlpha (0.8f));
    g.drawRoundedRectangle (infoPill, 6.0f, 1.0f);

    const double latMs = c.latencySamples * 1000.0 / juce::jmax (1.0, c.sampleRate);
    juce::String delayStr = c.isHeadphones ? "N/A (Auriculares)"
                          : (juce::String (c.activeDelayLRMs >= 0.0 ? "+" : "")
                             + juce::String (c.activeDelayLRMs, 2) + " ms");
    const juce::String infoText = "Latencia: " + juce::String (c.latencySamples) + " samples (" + juce::String (latMs, 2) + " ms)"
                                + "  |  Retardo L/R: " + delayStr
                                + "  |  Headroom: " + juce::String (c.headroomDb, 1) + " dB";
    g.setColour (textWhite.withAlpha (0.88f));
    g.setFont (bold (11.0f));
    g.drawText (infoText, infoPill.toNearestInt(), juce::Justification::centred);

    // Area del grafico
    const juce::Rectangle<float> plot (box.getX() + 42.0f, box.getY() + 92.0f, box.getWidth() - 80.0f, box.getHeight() - 128.0f);
    g.setColour (juce::Colour (0xff070914));
    g.fillRoundedRectangle (plot, 6.0f);

    auto xFor = [&plot] (double f)
    {
        return plot.getX() + plot.getWidth() * (float) (std::log (f / 20.0) / std::log (1000.0));
    };
    auto yFor = [&plot] (double db)
    {
        return plot.getCentreY() - (float) juce::jlimit (-12.0, 12.0, db) / 12.0f * plot.getHeight() * 0.5f;
    };

    const double freqs[] = { 20, 50, 100, 200, 500, 1000, 2000, 5000, 10000, 20000 };
    const char* fnames[] = { "20", "50", "100", "200", "500", "1k", "2k", "5k", "10k", "20k" };
    g.setFont (bold (10.5f));
    for (int i = 0; i < 10; ++i)
    {
        const float px = xFor (freqs[i]);
        g.setColour (borderMetal.withAlpha (0.35f));
        g.drawVerticalLine ((int) px, plot.getY(), plot.getBottom());
        g.setColour (textMuted);
        g.drawText (fnames[i], (int) (px - 18.0f), (int) (plot.getBottom() + 5.0f), 36, 16, juce::Justification::centred);
    }
    for (int db : { -12, -6, 0, 6, 12 })
    {
        const float py = yFor (db);
        g.setColour (db == 0 ? textWhite.withAlpha (0.35f) : borderMetal.withAlpha (0.35f));
        g.drawHorizontalLine ((int) py, plot.getX(), plot.getRight());
        const juce::String lbl = (db > 0 ? "+" : "") + juce::String (db) + " dB";
        g.setColour (textMuted);
        g.drawText (lbl, (int) (box.getX() + 4.0f), (int) (py - 8.0f), 36, 16, juce::Justification::centredRight);
        g.drawText (lbl, (int) (plot.getRight() + 4.0f), (int) (py - 8.0f), 34, 16, juce::Justification::centredLeft);
    }

    if (! c.valid)
    {
        g.setColour (textMuted);
        g.setFont (bold (14.0f));
        g.drawText ("SIN PERFIL - Pulsa CARGAR PERFIL o elige AURICULARES (ATH-M40x)",
                    plot.toNearestInt(), juce::Justification::centred);
        return;
    }

    auto strokeCurve = [&] (const std::vector<double>& vals, juce::Colour col, bool dashed, float thick)
    {
        if (vals.size() != c.freq.size()) return;
        juce::Path p;
        for (size_t i = 0; i < c.freq.size(); ++i)
        {
            const juce::Point<float> pt (xFor (c.freq[i]), yFor (vals[i]));
            if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
        }
        if (dashed)
        {
            const float dl[2] = { 6.0f, 5.0f };
            juce::Path dp;
            juce::PathStrokeType (thick).createDashedStroke (dp, p, dl, 2);
            g.setColour (col);
            g.fillPath (dp);
        }
        else
        {
            g.setColour (col.withAlpha (0.25f));
            g.strokePath (p, juce::PathStrokeType (thick + 2.6f));
            g.setColour (col);
            g.strokePath (p, juce::PathStrokeType (thick));
        }
    };

    strokeCurve (c.measL,  brightPurple, false, 2.0f);
    strokeCurve (c.measR,  brightBlue,   false, 2.0f);
    strokeCurve (c.corrL,  brightPurple.withAlpha (0.85f), true, 1.8f);
    strokeCurve (c.corrR,  brightBlue.withAlpha (0.85f),   true, 1.8f);
    strokeCurve (c.target, textWhite.withAlpha (0.90f),    false, 1.7f);
}

void CyberCanvas::drawMeters (juce::Graphics& g, const CyberRoomProcessor::Curves& c)
{
    const juce::Rectangle<float> box (1066.0f, 152.0f, 198.0f, 546.0f);
    drawCyberBox (g, box, "NIVELES (dBFS)", primaryBlue);

    drawTextCentered (g, "INPUT",  box.getX() + 44.0f,  box.getY() + 44.0f, 10.5f, textMuted, 64.0f);
    drawTextCentered (g, "OUTPUT", box.getX() + 102.0f, box.getY() + 44.0f, 10.5f, textMuted, 64.0f);
    drawTextCentered (g, "HEADROOM", box.getX() + 160.0f, box.getY() + 44.0f, 9.5f, textMuted, 64.0f);

    const float barTop = box.getY() + 64.0f;
    const float barH = box.getHeight() - 102.0f;
    const float xs[4] = { box.getX() + 30.0f, box.getX() + 48.0f, box.getX() + 88.0f, box.getX() + 106.0f };
    const char* chLbl[4] = { "L", "R", "L", "R" };

    for (int i = 0; i < 4; ++i)
    {
        const float db = juce::Decibels::gainToDecibels (processor.meters[i].load(), -60.0f);
        const float norm = juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f);
        constexpr int segs = 38;
        const float sh = barH / (float) segs;
        for (int s = 0; s < segs; ++s)
        {
            const float frac = (float) (s + 1) / (float) segs;
            const bool lit = frac <= norm;
            const juce::Colour col = frac > 0.92f ? juce::Colours::red
                                   : primaryBlue.interpolatedWith (neonPurple, frac * 0.65f);
            g.setColour (lit ? col : juce::Colour (0xff171c34));
            g.fillRoundedRectangle (xs[i], barTop + barH - (s + 1) * sh + 1.0f, 13.0f, sh - 2.0f, 1.5f);
        }
        drawTextCentered (g, chLbl[i], xs[i] + 6.5f, barTop + barH + 14.0f, 10.0f, textMuted, 20.0f);
    }

    // Columna de Headroom / GR
    const float hd = (float) c.headroomDb;
    const juce::Rectangle<float> hdBox (box.getX() + 138.0f, barTop, 42.0f, 70.0f);
    g.setColour (bgObsidian);
    g.fillRoundedRectangle (hdBox, 6.0f);
    g.setColour (borderMetal);
    g.drawRoundedRectangle (hdBox, 6.0f, 1.0f);
    drawTextCentered (g, juce::String (hd, 1) + " dB", hdBox.getCentreX(), hdBox.getCentreY(), 11.0f, brightBlue, 56.0f);
}

void CyberCanvas::paint (juce::Graphics& g)
{
    updateModeButtons();
    const auto c = processor.getCurves();

    // Fondo obsidiana
    juce::ColourGradient bg (juce::Colour (0xff090b17), 0.0f, 0.0f, bgObsidian, 0.0f, (float) getHeight(), false);
    g.setGradientFill (bg);
    g.fillAll();

    // Header
    g.setColour (bgObsidian.withAlpha (0.85f));
    g.fillRect (0, 0, getWidth(), 82);
    g.setColour (borderMetal.withAlpha (0.7f));
    g.drawHorizontalLine (82, 0.0f, (float) getWidth());

    // Icono waveform + titulo
    juce::Path wave;
    wave.startNewSubPath (26, 41);
    wave.lineTo (34, 41); wave.lineTo (39, 25); wave.lineTo (44, 57);
    wave.lineTo (50, 18); wave.lineTo (56, 62); wave.lineTo (62, 30);
    wave.lineTo (67, 48); wave.lineTo (72, 41); wave.lineTo (80, 41);
    g.setColour (brightBlue);
    g.strokePath (wave, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::ColourGradient titleG (brightBlue, 90.0f, 41.0f, brightPurple, 340.0f, 41.0f, false);
    g.setGradientFill (titleG);
    g.setFont (bold (26.0f));
    g.drawText ("CYBER ROOM PRO", 90, 22, 260, 36, juce::Justification::centredLeft);

    g.setColour (neonPurple.withAlpha (0.35f));
    g.fillRoundedRectangle (340.0f, 30.0f, 46.0f, 20.0f, 5.0f);
    g.setColour (textWhite);
    g.setFont (bold (11.5f));
    g.drawText ("v3.1", 340, 30, 46, 20, juce::Justification::centred);

    // Panel de perfil activo en header
    const juce::Rectangle<float> profBox (650.0f, 16.0f, 310.0f, 50.0f);
    g.setColour (panelBg);
    g.fillRoundedRectangle (profBox, 8.0f);
    g.setColour (borderMetal);
    g.drawRoundedRectangle (profBox, 8.0f, 1.0f);
    g.setColour (textMuted);
    g.setFont (bold (9.5f));
    g.drawText ("PERFIL ACTIVO:", (int) profBox.getX() + 12, (int) profBox.getY() + 6, 150, 14, juce::Justification::centredLeft);
    g.setColour (c.valid ? okGreen : textMuted);
    g.drawText (c.valid ? "CARGADO" : "SIN PERFIL", (int) profBox.getRight() - 96, (int) profBox.getY() + 6, 84, 14, juce::Justification::centredRight);
    g.setColour (textWhite);
    g.setFont (bold (12.5f));
    g.drawFittedText (c.valid ? c.name : (message.isNotEmpty() ? message : juce::String ("Ningun perfil cargado")),
                      (int) profBox.getX() + 12, (int) profBox.getY() + 22, (int) profBox.getWidth() - 24, 22,
                      juce::Justification::centredLeft, 1);

    // --- Columna izquierda ---
    drawCyberBox (g, { 16.0f, 152.0f, 316.0f, 204.0f }, "VOICING & FILTROS", neonPurple);
    drawTextCentered (g, "BASS TILT", 77, 196, 11.0f, textMuted, 100);
    drawTextCentered (g, "MID DIP",   175, 196, 11.0f, textMuted, 100);
    drawTextCentered (g, "AIR",       273, 196, 11.0f, textMuted, 100);

    auto valFmt = [] (float v, bool sign) { return juce::String (sign && v > 0.0f ? "+" : "") + juce::String (v, 1) + " dB"; };
    drawTextCentered (g, valFmt ((float) bass.getValue(), true), 77, 316, 12.0f, textWhite, 90);
    drawTextCentered (g, valFmt ((float) mid.getValue(), false), 175, 316, 12.0f, textWhite, 90);
    drawTextCentered (g, valFmt ((float) air.getValue(), true),  273, 316, 12.0f, textWhite, 90);

    drawCyberBox (g, { 16.0f, 366.0f, 152.0f, 142.0f }, "TRANSLATION", primaryBlue);
    drawCyberBox (g, { 176.0f, 366.0f, 156.0f, 142.0f }, "PHASE MODE", primaryBlue);
    const char* trLabels[4] = { "FLAT", "CAR", "LAPTOP", "PHONE" };
    const float trY[4] = { 414, 434, 454, 474 };
    const int trIdx = juce::roundToInt (translation.getValue());
    for (int i = 0; i < 4; ++i)
        drawTextCentered (g, trLabels[i], 138, trY[i], 9.5f, i == trIdx ? brightBlue : textMuted, 54);

    drawCyberBox (g, { 16.0f, 518.0f, 180.0f, 134.0f }, "ALINEAR RETARDO L/R", primaryBlue);
    juce::String alignLbl = c.isHeadphones ? "Modo Auriculares"
                          : (juce::String (c.delayLRMs >= 0.0 ? "+" : "") + juce::String (c.delayLRMs, 2) + " ms"
                             + (c.delayLRMs >= 0.0 ? " (L -> R)" : " (R -> L)"));
    drawTextCentered (g, alignLbl, 106, 616, 12.0f, c.isHeadphones ? textMuted : brightBlue, 156);

    drawCyberBox (g, { 204.0f, 518.0f, 128.0f, 134.0f }, "DRY / WET", primaryBlue);
    drawTextCentered (g, juce::String (juce::roundToInt (mix.getValue())) + "% WET", 268, 632, 11.5f, textWhite, 90);

    // Grafica central y medidores derechos
    drawGraph (g, c);
    drawMeters (g, c);
}

CyberRoomEditor::CyberRoomEditor (CyberRoomProcessor& p) : AudioProcessorEditor (&p), canvas (p)
{
    setLookAndFeel (&look);
    addAndMakeVisible (canvas);
    setResizable (true, true);
    setResizeLimits (960, 540, 1920, 1080);
    getConstrainer()->setFixedAspectRatio (1280.0 / 720.0);
    setSize (1280, 720);
}

CyberRoomEditor::~CyberRoomEditor() { setLookAndFeel (nullptr); }

void CyberRoomEditor::resized()
{
    const float sx = getWidth() / 1280.0f, sy = getHeight() / 720.0f;
    canvas.setTransform (juce::AffineTransform::scale (sx, sy));
}

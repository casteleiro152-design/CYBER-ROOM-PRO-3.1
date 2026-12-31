// Cyber Room Pro Measure v3.1
// Asistente de medicion de monitores con estetica Cyber (azul primario + morado neon),
// plano cuadrado 1:1 con referencia visual de triangulo equilatero 1.10 m,
// rastreador acustico estabilizado (filtro de mediana + suavizado),
// microfono tipo lapiz, volumen de clic ajustable, AUTO-MEDIR corregido (1.2 s reales)
// y cuenta regresiva de 5 s.
#include <juce_audio_utils/juce_audio_utils.h>
#include "../Common/Dsp.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace
{
// Paleta Cyber oscura: fondo obsidiana, azul primario vivo y morado neon
const juce::Colour bgObsidian   (0xff070811);
const juce::Colour panelBg      (0xff0e1020);
const juce::Colour panelInner   (0xff13162b);
const juce::Colour primaryBlue  (0xff1e6bff);
const juce::Colour brightBlue   (0xff4d96ff);
const juce::Colour neonPurple   (0xffa838ff);
const juce::Colour brightPurple (0xffcc66ff);
const juce::Colour okBlue       (0xff38b6ff);
const juce::Colour textWhite    (0xffedf1ff);
const juce::Colour textMuted    (0xff8e98b8);
const juce::Colour borderMetal  (0xff2c3658);

constexpr int    numPoints     = 9;
constexpr int    minPoints     = 3;
constexpr double sweepSeconds  = 5.0;
constexpr int    countdownSecs = 5;
constexpr double autoHoldMs    = 1200.0; // 1.2 segundos reales quieto en objetivo

struct Spot { const char* name; float x, y; bool heightOnly; };
const Spot spots[numPoints] = {
    { "Centro: tu posicion de mezcla, a la altura de los oidos",  0.0f,  0.0f,  false },
    { "30 cm a la izquierda del centro",                         -1.0f,  0.0f,  false },
    { "30 cm a la derecha del centro",                            1.0f,  0.0f,  false },
    { "30 cm hacia adelante (hacia los monitores)",               0.0f, -1.0f,  false },
    { "30 cm hacia atras",                                        0.0f,  1.0f,  false },
    { "Centro, 20 cm mas arriba (ajusta altura)",                -0.48f,-0.48f, true  },
    { "Centro, 20 cm mas abajo (ajusta altura)",                  0.48f, 0.48f, true  },
    { "30 cm a la izquierda y 20 cm adelante",                   -0.95f,-0.68f, false },
    { "30 cm a la derecha y 20 cm adelante",                      0.95f,-0.68f, false }
};

double median3 (double a, double b, double c)
{
    double arr[3] = { a, b, c };
    std::sort (arr, arr + 3);
    return arr[1];
}

// Dibuja un panel Cyber con bisel metalico y cabecera iluminada
void drawCyberPanel (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title,
                     juce::Colour accent = primaryBlue)
{
    const float cut = 10.0f;
    juce::Path p;
    p.startNewSubPath (r.getX() + cut, r.getY());
    p.lineTo (r.getRight() - cut, r.getY());
    p.lineTo (r.getRight(), r.getY() + cut);
    p.lineTo (r.getRight(), r.getBottom() - cut);
    p.lineTo (r.getRight() - cut, r.getBottom());
    p.lineTo (r.getX() + cut, r.getBottom());
    p.lineTo (r.getX(), r.getBottom() - cut);
    p.lineTo (r.getX(), r.getY() + cut);
    p.closeSubPath();

    juce::ColourGradient bgGrad (panelInner, r.getX(), r.getY(),
                                 panelBg, r.getX(), r.getBottom(), false);
    g.setGradientFill (bgGrad);
    g.fillPath (p);

    // Brillo exterior sutil
    g.setColour (accent.withAlpha (0.20f));
    g.strokePath (p, juce::PathStrokeType (3.0f));
    g.setColour (borderMetal.interpolatedWith (accent, 0.55f));
    g.strokePath (p, juce::PathStrokeType (1.3f));

    if (title.isNotEmpty())
    {
        const float tw = juce::jmin (r.getWidth() - 40.0f, 210.0f);
        const float tx = r.getCentreX() - tw * 0.5f;
        const juce::Rectangle<float> hdr (tx, r.getY() + 2.0f, tw, 18.0f);

        juce::Path badge;
        badge.startNewSubPath (hdr.getX(), hdr.getY());
        badge.lineTo (hdr.getRight(), hdr.getY());
        badge.lineTo (hdr.getRight() - 8.0f, hdr.getBottom());
        badge.lineTo (hdr.getX() + 8.0f, hdr.getBottom());
        badge.closeSubPath();

        g.setColour (bgObsidian.withAlpha (0.92f));
        g.fillPath (badge);
        g.setColour (accent.withAlpha (0.85f));
        g.strokePath (badge, juce::PathStrokeType (1.1f));

        g.setColour (brightBlue.interpolatedWith (textWhite, 0.45f));
        g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
        g.drawText (title, hdr.toNearestInt(), juce::Justification::centred);
    }
}

// Dibuja un monitor de estudio estilizado (L o R) con ondas sonoras
void drawMonitorIcon (juce::Graphics& g, float cx, float cy, const juce::String& label, bool isLeft)
{
    const float w = 36.0f, h = 48.0f;
    const juce::Rectangle<float> box (cx - w * 0.5f, cy - h * 0.5f, w, h);

    g.setColour (primaryBlue.withAlpha (0.18f));
    g.fillRoundedRectangle (box.expanded (3.0f), 7.0f);
    g.setColour (juce::Colour (0xff0c1228));
    g.fillRoundedRectangle (box, 5.0f);
    g.setColour (brightBlue);
    g.drawRoundedRectangle (box, 5.0f, 1.8f);

    // Letra L / R arriba
    g.setColour (textWhite);
    g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
    g.drawText (label, (int) box.getX(), (int) box.getY() + 2, (int) w, 15, juce::Justification::centred);

    // Cono / woofer
    const float wy = cy + 8.0f;
    g.setColour (primaryBlue.withAlpha (0.35f));
    g.fillEllipse (cx - 10.5f, wy - 10.5f, 21.0f, 21.0f);
    g.setColour (brightBlue);
    g.drawEllipse (cx - 10.5f, wy - 10.5f, 21.0f, 21.0f, 1.4f);
    g.fillEllipse (cx - 3.5f, wy - 3.5f, 7.0f, 7.0f);

    // Ondas sonoras apuntando hacia el centro
    const float startAngle = isLeft ? (juce::MathConstants<float>::pi * 0.62f)
                                    : (juce::MathConstants<float>::pi * 1.12f);
    const float endAngle   = isLeft ? (juce::MathConstants<float>::pi * 0.92f)
                                    : (juce::MathConstants<float>::pi * 1.42f);
    const float ox = isLeft ? box.getRight() + 2.0f : box.getX() - 2.0f;
    const float oy = box.getBottom() - 4.0f;

    for (int i = 1; i <= 3; ++i)
    {
        juce::Path arc;
        arc.addCentredArc (ox, oy, i * 8.5f, i * 8.5f, 0.0f, startAngle, endAngle, true);
        g.setColour (brightBlue.withAlpha (0.65f - i * 0.16f));
        g.strokePath (arc, juce::PathStrokeType (1.6f));
    }
}

// Microfono de medicion delgado tipo lapiz (la punta senala exactamente (tx, ty) sin tapar el numero)
void drawPencilMic (juce::Graphics& g, float tx, float ty, bool inZone, bool signalOk)
{
    const juce::Colour glowCol = inZone ? okBlue : (signalOk ? brightBlue : textMuted);

    // Punto de mira fino exactamente en la punta (tx, ty)
    g.setColour (glowCol.withAlpha (0.28f));
    g.fillEllipse (tx - 7.0f, ty - 7.0f, 14.0f, 14.0f);
    g.setColour (textWhite);
    g.fillEllipse (tx - 2.5f, ty - 2.5f, 5.0f, 5.0f);

    // El cuerpo del microfono tipo lapiz nace en diagonal abajo-izquierda para no obstruir el objetivo
    juce::Graphics::ScopedSaveState ss (g);
    g.addTransform (juce::AffineTransform::rotation (-juce::MathConstants<float>::pi * 0.25f, tx, ty));

    // Ahora el eje +X apunta hacia arriba-derecha y -X apunta hacia abajo-izquierda (el cuerpo)
    // Tubo delgado frontal (capsula de medicion tipo ECM8000)
    const juce::Rectangle<float> tip   (tx - 28.0f, ty - 2.6f, 24.0f, 5.2f);
    const juce::Rectangle<float> collar(tx - 35.0f, ty - 4.2f, 8.0f,  8.4f);
    const juce::Rectangle<float> body  (tx - 74.0f, ty - 5.2f, 40.0f, 10.4f);

    // Resplandor neon alrededor del lapiz
    g.setColour (glowCol.withAlpha (inZone ? 0.40f : 0.22f));
    g.fillRoundedRectangle (tip.expanded (2.0f), 3.0f);
    g.fillRoundedRectangle (body.expanded (2.0f), 4.0f);

    // Degradado metalico del cuerpo
    juce::ColourGradient metal (juce::Colour (0xffd2e0ff), tx - 50.0f, ty - 5.0f,
                                juce::Colour (0xff4e5d84), tx - 50.0f, ty + 5.0f, false);
    g.setGradientFill (metal);
    g.fillRoundedRectangle (body, 3.0f);
    g.fillRoundedRectangle (collar, 2.0f);
    g.fillRoundedRectangle (tip, 2.2f);

    // Contorno brillante
    g.setColour (glowCol);
    g.drawRoundedRectangle (body, 3.0f, 1.2f);
    g.drawRoundedRectangle (tip, 2.2f, 1.1f);

    // Rejilla en la punta y cable atras
    g.setColour (bgObsidian);
    g.fillRect (tx - 6.5f, ty - 2.2f, 2.0f, 4.4f);
    g.setColour (glowCol.withAlpha (0.8f));
    g.drawLine (tx - 74.0f, ty, tx - 88.0f, ty, 2.0f);
}

// LookAndFeel Cyber: botones capsula redondeados con brillo azul primario y morado neon
class CyberLookAndFeel : public juce::LookAndFeel_V4
{
public:
    CyberLookAndFeel()
    {
        setColour (juce::ResizableWindow::backgroundColourId, bgObsidian);
        setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff121528));
        setColour (juce::ComboBox::outlineColourId, borderMetal);
        setColour (juce::ComboBox::textColourId, textWhite);
        setColour (juce::ComboBox::arrowColourId, brightBlue);
        setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff101326));
        setColour (juce::PopupMenu::textColourId, textWhite);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, primaryBlue.withAlpha (0.55f));
        setColour (juce::Label::textColourId, textMuted);
        setColour (juce::ListBox::backgroundColourId, juce::Colour (0xff0d1020));
        setColour (juce::ListBox::textColourId, textWhite);
        setColour (juce::ScrollBar::thumbColourId, primaryBlue.withAlpha (0.7f));
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& button,
                               const juce::Colour&, bool isHighlighted, bool isDown) override
    {
        auto bounds = button.getLocalBounds().toFloat().reduced (1.5f);
        const float radius = bounds.getHeight() * 0.48f; // Capsula redondeada

        const bool toggled = button.getToggleState();
        const bool isPurple = button.getProperties().getWithDefault ("cyberPurple", false);
        const juce::Colour accent = isPurple ? neonPurple : primaryBlue;
        const juce::Colour hi     = isPurple ? brightPurple : brightBlue;

        // Fondo oscuro metalico o iluminado si esta activo
        juce::Colour topCol = toggled ? accent.withAlpha (0.42f) : juce::Colour (0xff171b33);
        juce::Colour botCol = toggled ? accent.withAlpha (0.18f) : juce::Colour (0xff0d1022);
        if (isDown)           { topCol = accent.withAlpha (0.55f); botCol = accent.withAlpha (0.28f); }
        else if (isHighlighted) { topCol = topCol.brighter (0.15f); }

        juce::ColourGradient grad (topCol, bounds.getX(), bounds.getY(),
                                   botCol, bounds.getX(), bounds.getBottom(), false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (bounds, radius);

        // Glow exterior suave
        if (toggled || isHighlighted)
        {
            g.setColour (accent.withAlpha (toggled ? 0.32f : 0.16f));
            g.drawRoundedRectangle (bounds.expanded (1.0f), radius, 3.0f);
        }

        // Borde neon
        g.setColour (toggled ? hi : accent.withAlpha (0.85f));
        g.drawRoundedRectangle (bounds, radius, toggled ? 1.9f : 1.3f);
    }

    void drawButtonText (juce::Graphics& g, juce::TextButton& button, bool, bool) override
    {
        const float fontSize = juce::jlimit (10.5f, 13.0f, button.getHeight() * 0.44f);
        g.setFont (juce::Font (juce::FontOptions (fontSize, juce::Font::bold)));
        g.setColour (button.isEnabled() ? textWhite : textMuted);
        g.drawFittedText (button.getButtonText(), button.getLocalBounds().reduced (6, 2),
                          juce::Justification::centred, 1);
    }

    void drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float, float, const juce::Slider::SliderStyle,
                           juce::Slider&) override
    {
        const float cy = y + height * 0.5f;
        const float trackH = 5.0f;
        const juce::Rectangle<float> track ((float) x + 6.0f, cy - trackH * 0.5f,
                                            (float) width - 12.0f, trackH);

        g.setColour (juce::Colour (0xff191e38));
        g.fillRoundedRectangle (track, 2.5f);

        const float fillW = juce::jlimit (0.0f, track.getWidth(), sliderPos - track.getX());
        juce::ColourGradient fillGrad (primaryBlue, track.getX(), cy,
                                       neonPurple, track.getRight(), cy, false);
        g.setGradientFill (fillGrad);
        g.fillRoundedRectangle (track.getX(), track.getY(), fillW, trackH, 2.5f);

        // Thumb iluminado
        const float tx = juce::jlimit (track.getX(), track.getRight(), sliderPos);
        g.setColour (brightBlue.withAlpha (0.35f));
        g.fillEllipse (tx - 10.0f, cy - 10.0f, 20.0f, 20.0f);
        g.setColour (textWhite);
        g.fillRoundedRectangle (tx - 4.0f, cy - 7.5f, 8.0f, 15.0f, 3.0f);
        g.setColour (brightBlue);
        g.drawRoundedRectangle (tx - 4.0f, cy - 7.5f, 8.0f, 15.0f, 3.0f, 1.3f);
    }
};
} // namespace

class MeasureComponent : public juce::Component,
                         private juce::AudioIODeviceCallback,
                         private juce::Timer
{
public:
    MeasureComponent()
    {
        setLookAndFeel (&cyberLAF);

        devices.initialise (2, 2, nullptr, true);
        selector = std::make_unique<juce::AudioDeviceSelectorComponent> (
            devices, 1, 8, 2, 2, false, false, false, false);
        selectorViewport.setViewedComponent (selector.get(), false);
        selectorViewport.setScrollBarsShown (true, false);
        addAndMakeVisible (selectorViewport);

        micChannel.addItem ("Microfono: 1a entrada activa", 1);
        micChannel.addItem ("Microfono: 2a entrada activa", 2);
        micChannel.setSelectedId (1);
        addAndMakeVisible (micChannel);

        // Slider de volumen del clic del rastreador
        clickVolSlider.setSliderStyle (juce::Slider::LinearHorizontal);
        clickVolSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        clickVolSlider.setRange (0.20, 3.00, 0.05);
        clickVolSlider.setValue (1.30);
        clickVolSlider.onValueChange = [this]
        {
            clickGain.store ((float) clickVolSlider.getValue());
        };
        addAndMakeVisible (clickVolSlider);

        // Botones del rastreador
        trackButton.setClickingTogglesState (true);
        trackButton.onClick = [this] { toggleTracking(); };
        setCenterButton.onClick = [this] { captureCenterReference(); };
        autoMeasureButton.setClickingTogglesState (true);
        autoMeasureButton.getProperties().set ("cyberPurple", true);

        for (auto* b : { &trackButton, &setCenterButton, &autoMeasureButton })
            addAndMakeVisible (*b);

        // Botones de medicion
        resetButton.getProperties().set ("cyberPurple", true);
        for (auto* b : { &noiseButton, &calButton, &measureButton, &undoButton, &saveButton, &resetButton })
            addAndMakeVisible (*b);

        noiseButton.setClickingTogglesState (true);
        noiseButton.onClick = [this]
        {
            const int m = mode.load();
            if (m == sweeping || m == countdown) { noiseButton.setToggleState (false, juce::dontSendNotification); return; }
            if (noiseButton.getToggleState())
            {
                trackButton.setToggleState (false, juce::dontSendNotification);
                mode = noise;
                say ("Ruido rosa activo. Ajusta ganancia entre -30 y -15 dBFS y deten.");
            }
            else
            {
                mode = idle;
            }
        };

        calButton.onClick = [this] { loadMicCalibration(); };

        measureButton.onClick = [this]
        {
            if (mode.load() == countdown)
            {
                mode = idle;
                say ("Cuenta regresiva cancelada.");
                return;
            }
            startMeasurement();
        };

        undoButton.onClick = [this]
        {
            const int m = mode.load();
            if (m == sweeping || m == countdown || left.empty()) return;
            left.pop_back();
            right.pop_back();
            if (! pointDelaysMs.empty()) pointDelaysMs.pop_back();
            updatePreviewProfile();
            say ("Punto borrado. Vuelve a medirlo.");
        };

        saveButton.onClick = [this] { saveProfile(); };

        resetButton.onClick = [this]
        {
            const int m = mode.load();
            if (m == sweeping || m == countdown) return;
            left.clear();
            right.clear();
            pointDelaysMs.clear();
            hasCenterRef = false;
            previewProfile = {};
            resetTrackerFilter();
            say ("Medicion reiniciada.");
        };

        say ("Activa +48V. Baja monitores. Cierra REAPER antes de medir.");
        devices.addAudioCallback (this);
        setSize (1280, 760);
        startTimerHz (30);
    }

    ~MeasureComponent() override
    {
        stopTimer();
        devices.removeAudioCallback (this);
        selectorViewport.setViewedComponent (nullptr, false);
        setLookAndFeel (nullptr);
    }

    void paint (juce::Graphics& g) override
    {
        // Fondo obsidiana oscuro con leve gradiente vertical cyber
        juce::ColourGradient bg (juce::Colour (0xff090b17), 0.0f, 0.0f,
                                 bgObsidian, 0.0f, (float) getHeight(), false);
        g.setGradientFill (bg);
        g.fillAll();

        // Titulo superior sobre la columna izquierda
        {
            const auto titleBox = titleRect.toFloat();
            juce::ColourGradient tGrad (brightBlue, titleBox.getX(), titleBox.getY(),
                                        brightPurple, titleBox.getRight(), titleBox.getY(), false);
            g.setGradientFill (tGrad);
            g.setFont (juce::Font (juce::FontOptions (23.0f, juce::Font::bold)));
            g.drawFittedText ("CYBER ROOM PRO MEASURE", titleRect, juce::Justification::centred, 1);

            // Linea de acento neon bajo el titulo
            juce::ColourGradient lineG (primaryBlue.withAlpha (0.0f), titleBox.getX(), titleBox.getBottom(),
                                        brightBlue, titleBox.getCentreX(), titleBox.getBottom(), false);
            lineG.addColour (1.0, neonPurple.withAlpha (0.0f));
            g.setGradientFill (lineG);
            g.fillRect (titleBox.getX() + 18.0f, titleBox.getBottom() - 2.0f, titleBox.getWidth() - 36.0f, 2.0f);
        }

        // Paneles de la columna izquierda
        drawCyberPanel (g, audioPanelRect.toFloat(),   "CONFIGURACION DE AUDIO", primaryBlue);
        drawCyberPanel (g, trackerPanelRect.toFloat(), "RASTREADOR ACUSTICO",    primaryBlue);
        drawCyberPanel (g, measurePanelRect.toFloat(), "CONTROLES DE MEDICION",  neonPurple);
        drawCyberPanel (g, previewPanelRect.toFloat(), "NIVEL Y VISTA PREVIA",   primaryBlue);

        // Etiqueta VOLUMEN CLIC
        g.setColour (textMuted);
        g.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
        const int pct = juce::roundToInt (clickGain.load() * 100.0f);
        g.drawText ("VOLUMEN CLIC (" + juce::String (pct) + "%)",
                    clickVolLabelRect, juce::Justification::centred);

        // Medidor LED segmentado + grafica compacta en panel NIVEL Y VISTA PREVIA
        drawInputMeter (g, meterRect.toFloat());
        drawPreviewGraph (g, previewGraphRect.toFloat());

        // Pie de estado compacto debajo de la columna izquierda
        g.setColour (textMuted.interpolatedWith (textWhite, 0.35f));
        g.setFont (juce::Font (juce::FontOptions (11.5f)));
        g.drawFittedText (status, footerRect, juce::Justification::centred, 2);

        // Encabezado del punto actual sobre el mapa derecho
        const int done = (int) left.size();
        const int current = juce::jmin (done, numPoints - 1);
        g.setFont (juce::Font (juce::FontOptions (17.5f, juce::Font::bold)));
        g.setColour (textWhite);
        const juce::String heading = done < numPoints
            ? ("Punto " + juce::String (current + 1) + " de " + juce::String (numPoints) + ": " + spots[current].name)
            : juce::String ("Los 9 puntos estan medidos. Revisa la vista previa y pulsa GUARDAR PERFIL.");
        g.drawFittedText (heading, mapHeaderRect, juce::Justification::centred, 1);

        // GRAN MAPA CUADRADO 1:1 (protagonista de la ventana)
        drawRoomMap (g, mapPanelRect.toFloat(), done, current);
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced (14, 10);

        // Columna izquierda compacta (~32% del ancho, max 410 px)
        const int leftW = juce::jlimit (340, 415, (int) (area.getWidth() * 0.325f));
        auto leftCol = area.removeFromLeft (leftW);
        area.removeFromLeft (14); // Separacion limpia

        // Columna derecha (todo el resto para el mapa cuadrado gigante)
        mapHeaderRect = area.removeFromTop (30);
        area.removeFromTop (6);
        mapPanelRect = area;

        // --- Distribucion vertical de la columna izquierda ---
        titleRect = leftCol.removeFromTop (36);
        leftCol.removeFromTop (6);

        footerRect = leftCol.removeFromBottom (26);
        leftCol.removeFromBottom (4);

        const int availH = leftCol.getHeight();
        const int audioH   = juce::jlimit (175, 255, (int) (availH * 0.34f));
        const int trackerH = juce::jlimit (142, 168, (int) (availH * 0.23f));
        const int measureH = juce::jlimit (116, 134, (int) (availH * 0.19f));

        audioPanelRect = leftCol.removeFromTop (audioH);
        leftCol.removeFromTop (7);
        trackerPanelRect = leftCol.removeFromTop (trackerH);
        leftCol.removeFromTop (7);
        measurePanelRect = leftCol.removeFromTop (measureH);
        leftCol.removeFromTop (7);
        previewPanelRect = leftCol;

        // Contenido de CONFIGURACION DE AUDIO
        auto aIn = audioPanelRect.reduced (10, 8);
        aIn.removeFromTop (16);
        auto micRow = aIn.removeFromBottom (24);
        aIn.removeFromBottom (4);
        selectorViewport.setBounds (aIn);
        const int selW = juce::jmax (260, aIn.getWidth() - 14);
        const int selH = juce::jmax (aIn.getHeight(), 265);
        selector->setBounds (0, 0, selW, selH);
        micChannel.setBounds (micRow);

        // Contenido de RASTREADOR ACUSTICO
        auto tIn = trackerPanelRect.reduced (12, 8);
        tIn.removeFromTop (16);
        clickVolLabelRect = tIn.removeFromTop (14);
        clickVolSlider.setBounds (tIn.removeFromTop (22));
        tIn.removeFromTop (4);
        const int btnGap = 5;
        const int tBtnH = juce::jmax (24, (tIn.getHeight() - btnGap * 2) / 3);
        trackButton.setBounds (tIn.removeFromTop (tBtnH));
        tIn.removeFromTop (btnGap);
        setCenterButton.setBounds (tIn.removeFromTop (tBtnH));
        tIn.removeFromTop (btnGap);
        autoMeasureButton.setBounds (tIn.removeFromTop (tBtnH));

        // Contenido de CONTROLES DE MEDICION
        auto mIn = measurePanelRect.reduced (12, 8);
        mIn.removeFromTop (16);
        const int mGap = 5;
        const int rowH = juce::jmax (24, (mIn.getHeight() - mGap * 2) / 3);
        measureButton.setBounds (mIn.removeFromTop (rowH));
        mIn.removeFromTop (mGap);

        auto row2 = mIn.removeFromTop (rowH);
        const int w3 = (row2.getWidth() - 10) / 3;
        noiseButton.setBounds (row2.removeFromLeft (w3));
        row2.removeFromLeft (5);
        calButton.setBounds (row2.removeFromLeft (w3));
        row2.removeFromLeft (5);
        undoButton.setBounds (row2);

        mIn.removeFromTop (mGap);
        auto row3 = mIn.removeFromTop (rowH);
        const int w2 = (row3.getWidth() - 6) / 2;
        saveButton.setBounds (row3.removeFromLeft (w2));
        row3.removeFromLeft (6);
        resetButton.setBounds (row3);

        // Contenido de NIVEL Y VISTA PREVIA
        auto pIn = previewPanelRect.reduced (10, 8);
        pIn.removeFromTop (16);
        meterRect = pIn.removeFromTop (30);
        pIn.removeFromTop (4);
        previewGraphRect = pIn;
    }

private:
    enum Mode { idle, noise, tracking, countdown, sweeping, finished, aborted };

    void say (const juce::String& s) { status = s; repaint(); }

    void resetTrackerFilter()
    {
        histCount = 0;
        outlierStreak = 0;
        micInTargetZone = false;
        inZoneStartMs = 0.0;
        autoHoldProgress = 0.0f;
    }

    void drawInputMeter (juce::Graphics& g, juce::Rectangle<float> box)
    {
        const float db = juce::Decibels::gainToDecibels (level.load(), -60.0f);
        g.setColour (textMuted);
        g.setFont (juce::Font (juce::FontOptions (10.5f)));
        g.drawText ("Entrada: " + juce::String (db, 1) + " dBFS (ideal: -30 a -15)",
                    (int) box.getX(), (int) box.getY(), (int) box.getWidth(), 14, juce::Justification::centred);

        const auto bar = box.withTrimmedTop (16.0f).reduced (2.0f, 1.0f);
        const float norm = juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f);
        constexpr int numSegs = 32;
        const float segW = bar.getWidth() / (float) numSegs;

        for (int i = 0; i < numSegs; ++i)
        {
            const float frac = (float) (i + 1) / (float) numSegs;
            const bool lit = frac <= norm;
            juce::Colour c = frac > 0.92f ? juce::Colours::red
                           : primaryBlue.interpolatedWith (neonPurple, frac);
            g.setColour (lit ? c : juce::Colour (0xff191e36));
            g.fillRoundedRectangle (bar.getX() + i * segW + 1.0f, bar.getY(),
                                    juce::jmax (2.0f, segW - 2.0f), bar.getHeight(), 1.5f);
        }
    }

    void drawPreviewGraph (juce::Graphics& g, juce::Rectangle<float> box)
    {
        g.setColour (juce::Colour (0xff070914));
        g.fillRoundedRectangle (box, 6.0f);
        g.setColour (borderMetal.withAlpha (0.85f));
        g.drawRoundedRectangle (box, 6.0f, 1.0f);

        const auto plot = box.reduced (22.0f, 15.0f).translated (4.0f, 2.0f);
        if (plot.getHeight() < 16.0f || plot.getWidth() < 40.0f) return;

        auto xFor = [&plot] (double f)
        {
            return plot.getX() + plot.getWidth() * (float) (std::log (f / 20.0) / std::log (1000.0));
        };
        auto yFor = [&plot] (double db)
        {
            return plot.getCentreY() - (float) juce::jlimit (-12.0, 12.0, db) / 12.0f * plot.getHeight() * 0.5f;
        };

        const double freqs[] = { 20, 100, 1000, 10000, 20000 };
        for (double f : freqs)
        {
            g.setColour (borderMetal.withAlpha (0.35f));
            g.drawVerticalLine ((int) xFor (f), plot.getY(), plot.getBottom());
        }
        g.setColour (textWhite.withAlpha (0.28f));
        g.drawHorizontalLine ((int) yFor (0.0), plot.getX(), plot.getRight());

        g.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::bold)));
        g.setColour (brightPurple);
        g.drawText ("L", (int) box.getX() + 6, (int) plot.getY(), 12, 12, juce::Justification::centredLeft);
        g.setColour (brightBlue);
        g.drawText ("R", (int) box.getX() + 6, (int) plot.getBottom() - 12, 12, 12, juce::Justification::centredLeft);

        g.setColour (textMuted);
        juce::String hdr = "VISTA PREVIA L/R (" + juce::String ((int) left.size()) + "/" + juce::String (numPoints) + ")";
        g.drawText (hdr, (int) box.getX() + 20, (int) box.getY() + 1, (int) box.getWidth() - 26, 13,
                    juce::Justification::centred);

        if (! previewProfile.valid())
        {
            g.setColour (textMuted.withAlpha (0.7f));
            g.setFont (juce::Font (juce::FontOptions (10.5f)));
            g.drawText ("Mide 1 punto para ver curvas L/R", plot.toNearestInt(), juce::Justification::centred);
            return;
        }

        auto drawCurve = [&] (const std::vector<double>& vals, juce::Colour col)
        {
            juce::Path p;
            for (size_t i = 0; i < previewProfile.freq.size(); ++i)
            {
                const juce::Point<float> pt (xFor (previewProfile.freq[i]), yFor (vals[i]));
                if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
            }
            g.setColour (col.withAlpha (0.30f));
            g.strokePath (p, juce::PathStrokeType (3.5f));
            g.setColour (col);
            g.strokePath (p, juce::PathStrokeType (1.6f));
        };
        drawCurve (previewProfile.left, brightPurple);
        drawCurve (previewProfile.right, brightBlue);
    }

    void drawRoomMap (juce::Graphics& g, juce::Rectangle<float> box, int done, int current)
    {
        drawCyberPanel (g, box, {}, primaryBlue);

        // Subtitulo superior del mapa (referencia visual 1.10 m)
        g.setColour (textMuted.interpolatedWith (textWhite, 0.35f));
        g.setFont (juce::Font (juce::FontOptions (12.5f, juce::Font::bold)));
        g.drawText ("VISTA DESDE ARRIBA (Plano 1:1 - Triangulo Equilatero 1.10 m)",
                    (int) box.getX() + 12, (int) box.getY() + 8, (int) box.getWidth() - 24, 18,
                    juce::Justification::centred);

        // Area util cuadrada 1:1 dentro del panel derecho (sin deformar ejes X/Y)
        const auto inner = box.reduced (18.0f, 36.0f).translated (0.0f, 10.0f);
        const float side = juce::jmin (inner.getWidth(), inner.getHeight());
        const juce::Rectangle<float> sq (inner.getCentreX() - side * 0.5f,
                                         inner.getCentreY() - side * 0.5f,
                                         side, side);

        // Cuadricula cuadrada sutil (escala 1:1)
        const int gridDivs = 12;
        const float step = side / (float) gridDivs;
        g.setColour (primaryBlue.withAlpha (0.10f));
        for (int i = 0; i <= gridDivs; ++i)
        {
            const float gx = sq.getX() + i * step;
            const float gy = sq.getY() + i * step;
            g.drawLine (gx, sq.getY(), gx, sq.getBottom(), 1.0f);
            g.drawLine (sq.getX(), gy, sq.getRight(), gy, 1.0f);
        }

        // Geometria proporcional real (1.10 m = triangulo equilatero, puntos a +/-30 cm)
        // Lado del triangulo equilatero = 110 cm; altura = 110 * sqrt(3)/2 = 95.26 cm.
        // Colocamos el Punto 1 (centro de escucha) en (cx, cy) y escalamos en pixeles por cm.
        const float pxPerCm = side / 150.0f; // 150 cm visibles de ancho/alto -> gran espacio!
        const float cx = sq.getCentreX();
        const float cy = sq.getY() + side * 0.64f; // Deja espacio arriba para monitores y abajo para Punto 5

        const float triSidePx   = 110.0f * pxPerCm;
        const float triHeightPx = triSidePx * 0.8660254f; // sqrt(3)/2
        const float monLx = cx - triSidePx * 0.5f;
        const float monRx = cx + triSidePx * 0.5f;
        const float monY  = cy - triHeightPx;

        // Anillos de radar concentricos centrados en el Punto 1 (15 cm, 30 cm, 45 cm)
        for (float cmR : { 15.0f, 30.0f, 45.0f })
        {
            const float rPx = cmR * pxPerCm;
            g.setColour (primaryBlue.withAlpha (cmR == 30.0f ? 0.30f : 0.16f));
            g.drawEllipse (cx - rPx, cy - rPx, rPx * 2.0f, rPx * 2.0f, cmR == 30.0f ? 1.4f : 1.0f);
        }
        // Ejes cruzados por el centro
        g.setColour (primaryBlue.withAlpha (0.20f));
        g.drawLine (cx - 48.0f * pxPerCm, cy, cx + 48.0f * pxPerCm, cy, 1.0f);
        g.drawLine (cx, cy - 48.0f * pxPerCm, cx, cy + 48.0f * pxPerCm, 1.0f);

        // Lineas punteadas del triangulo equilatero de referencia (1.10 m - solo visual)
        const float dashLen[2] = { 6.0f, 5.0f };
        auto drawDashed = [&] (float x1, float y1, float x2, float y2)
        {
            juce::Path p;
            p.startNewSubPath (x1, y1);
            p.lineTo (x2, y2);
            juce::Path dashed;
            juce::PathStrokeType (1.4f).createDashedStroke (dashed, p, dashLen, 2);
            g.setColour (brightBlue.withAlpha (0.55f));
            g.fillPath (dashed);
        };
        drawDashed (monLx + 22.0f, monY, monRx - 22.0f, monY);
        drawDashed (monLx + 10.0f, monY + 20.0f, cx, cy);
        drawDashed (monRx - 10.0f, monY + 20.0f, cx, cy);

        // Etiquetas visuales 1.10 m (110 cm)
        g.setColour (brightBlue.interpolatedWith (textWhite, 0.35f));
        g.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
        g.drawText ("1.10 m (110 cm)", (int) (cx - 65.0f), (int) (monY + 6.0f), 130, 16, juce::Justification::centred);
        g.drawText ("1.10 m (110 cm)", (int) ((monLx + cx) * 0.5f - 82.0f), (int) ((monY + cy) * 0.5f - 8.0f), 110, 16, juce::Justification::centredRight);
        g.drawText ("1.10 m (110 cm)", (int) ((monRx + cx) * 0.5f - 28.0f), (int) ((monY + cy) * 0.5f - 8.0f), 110, 16, juce::Justification::centredLeft);

        // Monitores L y R
        drawMonitorIcon (g, monLx, monY, "L", true);
        drawMonitorIcon (g, monRx, monY, "R", false);

        // Escala de los 9 puntos (1.0 = 30 cm reales en plano 1:1)
        const float spotScale = 30.0f * pxPerCm;

        for (int i = 0; i < numPoints; ++i)
        {
            const bool isCurrent = (i == current && done < numPoints);
            const bool isDone    = (i < done);
            const float x = cx + spots[i].x * spotScale;
            const float y = cy + spots[i].y * spotScale;
            const float r = isCurrent ? 18.0f : 14.5f;

            if (isCurrent)
            {
                // Halo del objetivo activo
                const juce::Colour haloCol = micInTargetZone ? okBlue : primaryBlue;
                g.setColour (haloCol.withAlpha (0.20f));
                g.fillEllipse (x - 32.0f, y - 32.0f, 64.0f, 64.0f);
                g.setColour (haloCol.withAlpha (0.55f));
                g.drawEllipse (x - 25.0f, y - 25.0f, 50.0f, 50.0f, 1.5f);

                // Anillo de progreso en vivo para AUTO-MEDIR (0% -> 100%)
                if (autoHoldProgress > 0.01f)
                {
                    juce::Path prog;
                    const float startA = -juce::MathConstants<float>::halfPi;
                    const float endA   = startA + juce::MathConstants<float>::twoPi * autoHoldProgress;
                    prog.addCentredArc (x, y, 25.0f, 25.0f, 0.0f, startA, endA, true);
                    g.setColour (brightPurple);
                    g.strokePath (prog, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                }
            }

            // Circulo del punto
            g.setColour (isDone ? neonPurple.withAlpha (0.85f)
                                : (isCurrent ? primaryBlue : juce::Colour (0xff1a1f38)));
            g.fillEllipse (x - r, y - r, r * 2.0f, r * 2.0f);

            g.setColour (isDone ? brightPurple : (isCurrent ? textWhite : brightBlue.withAlpha (0.7f)));
            g.drawEllipse (x - r, y - r, r * 2.0f, r * 2.0f, isCurrent ? 2.0f : 1.3f);

            g.setColour (textWhite);
            g.setFont (juce::Font (juce::FontOptions (isCurrent ? 15.0f : 13.0f, juce::Font::bold)));
            g.drawText (juce::String (i + 1), (int) (x - r), (int) (y - r), (int) (r * 2.0f), (int) (r * 2.0f),
                        juce::Justification::centred);
        }

        // Microfono tipo lapiz en tiempo real cuando el rastreador esta activo
        if (mode.load() == tracking)
        {
            const float mx = cx + juce::jlimit (-2.2f, 2.2f, micNormX) * spotScale;
            const float my = cy + juce::jlimit (-2.2f, 1.6f, micNormY) * spotScale;
            drawPencilMic (g, mx, my, micInTargetZone, micSignalOk);
        }

        // Barra inferior de telemetria dentro del mapa (sin decimales largos!)
        const int xCm = juce::roundToInt (micNormX * 30.0f);
        const int yCm = juce::roundToInt (micNormY * 30.0f);
        juce::String readout;
        if (mode.load() == tracking)
        {
            if (! micSignalOk)
                readout = "Rastreador esperando senal de clics (sube VOLUMEN CLIC si es necesario)...";
            else if (! hasCenterRef)
                readout = "Pon el micro en Punto 1 y pulsa FIJAR CENTRO  |  Retardo L/R: "
                          + juce::String (liveDelayLRMs, 2) + " ms";
            else if (micInTargetZone && autoMeasureButton.getToggleState())
                readout = "EN POSICION (" + juce::String (juce::roundToInt (autoHoldProgress * 100.0f))
                          + "%) - manten quieto para AUTO-MEDIR...";
            else if (micInTargetZone)
                readout = "EN POSICION - listo para pulsar MEDIR PUNTO  |  Micro X: "
                          + juce::String (xCm) + " cm  |  Y: " + juce::String (yCm) + " cm";
            else
                readout = "Micro X: " + juce::String (xCm) + " cm  |  Y: " + juce::String (yCm)
                          + " cm  |  Retardo L/R: " + juce::String (liveDelayLRMs, 2) + " ms";
        }
        else
        {
            readout = "Micro X: " + juce::String (xCm) + " cm  |  Y: " + juce::String (yCm)
                      + " cm  |  Retardo L/R: " + juce::String (previewProfile.delayLRMs, 2) + " ms";
        }

        g.setFont (juce::Font (juce::FontOptions (12.5f, juce::Font::bold)));
        g.setColour (micInTargetZone ? okBlue : textWhite.withAlpha (0.9f));
        g.drawText (readout, (int) box.getX() + 14, (int) box.getBottom() - 26,
                    (int) box.getWidth() - 28, 20, juce::Justification::centred);

        // Cuenta regresiva grande superpuesta al mapa
        if (mode.load() == countdown)
        {
            const int secLeft = juce::jlimit (1, countdownSecs, countdownDisplaySec.load());
            g.setColour (juce::Colour (0xd8070812));
            g.fillRoundedRectangle (box.reduced (4.0f), 10.0f);
            g.setColour (brightBlue);
            g.setFont (juce::Font (juce::FontOptions (120.0f, juce::Font::bold)));
            g.drawText (juce::String (secLeft), box.toNearestInt().translated (0, -24), juce::Justification::centred);
            g.setColour (textWhite);
            g.setFont (juce::Font (juce::FontOptions (18.0f, juce::Font::bold)));
            g.drawText ("Suelta el mouse y quedate quieto...",
                        (int) box.getX(), (int) box.getCentreY() + 65, (int) box.getWidth(), 30,
                        juce::Justification::centred);
        }
    }

    void toggleTracking()
    {
        const int m = mode.load();
        if (m == sweeping || m == countdown)
        {
            trackButton.setToggleState (false, juce::dontSendNotification);
            return;
        }
        if (! trackButton.getToggleState())
        {
            mode = idle;
            resetTrackerFilter();
            say ("Rastreador detenido.");
            return;
        }
        auto* device = devices.getCurrentAudioDevice();
        if (device == nullptr || device->getActiveInputChannels().isZero()
            || device->getActiveOutputChannels().countNumberOfSetBits() < 2)
        {
            trackButton.setToggleState (false, juce::dontSendNotification);
            say ("Activa 1 entrada y 2 salidas en CONFIGURACION DE AUDIO.");
            return;
        }

        noiseButton.setToggleState (false, juce::dontSendNotification);
        mode = idle;
        {
            const juce::ScopedLock sl (devices.getAudioCallbackLock());
            sampleRate = device->getCurrentSampleRate();
            trackChirp = cyber::makeTrackerChirp (sampleRate);
            trackWindow = (size_t) (sampleRate * 0.14); // 140 ms por canal (~3.5 Hz de actualizacion)
            trackWorkL.assign (trackWindow, 0.0f);
            trackWorkR.assign (trackWindow, 0.0f);
            trackReadyL.assign (trackWindow, 0.0f);
            trackReadyR.assign (trackWindow, 0.0f);
            trackPos = 0;
            trackReady = false;
            micIndex = micChannel.getSelectedId() - 1;
            mode = tracking;
        }
        micSignalOk = false;
        resetTrackerFilter();
        say (hasCenterRef
             ? "Rastreador activo: guia el lapiz hacia el punto iluminado."
             : "Rastreador activo: pon el micro en Punto 1 y pulsa FIJAR CENTRO.");
    }

    void captureCenterReference()
    {
        if (mode.load() != tracking || ! micSignalOk)
        {
            say ("Activa RASTREAR MICRO y verifica que escuche los clics antes de fijar centro.");
            return;
        }
        refDelayL = filteredDelayL;
        refDelayR = filteredDelayR;
        hasCenterRef = true;
        micNormX = 0.0f;
        micNormY = 0.0f;
        inZoneStartMs = 0.0;
        autoHoldProgress = 0.0f;
        say ("Centro fijado (0, 0). Mueve el microfono y el lapiz te guiara.");
    }

    void processTrackingFrame()
    {
        std::vector<float> bufL, bufR;
        {
            const juce::ScopedLock sl (trackBufLock);
            bufL = trackReadyL;
            bufR = trackReadyR;
        }
        double snrL = 0.0, snrR = 0.0;
        const double dL = cyber::findChirpDelaySamples (bufL, trackChirp, snrL);
        const double dR = cyber::findChirpDelaySamples (bufR, trackChirp, snrR);

        if (dL < 0.0 || dR < 0.0 || snrL < 4.2 || snrR < 4.2)
        {
            micSignalOk = false;
            micInTargetZone = false;
            inZoneStartMs = 0.0;
            autoHoldProgress = 0.0f;
            return;
        }

        // Filtro de mediana de 3 muestras para matar picos/rebotes de un solo cuadro
        histL[histCount % 3] = dL;
        histR[histCount % 3] = dR;
        ++histCount;

        const double medL = (histCount >= 3) ? median3 (histL[0], histL[1], histL[2]) : dL;
        const double medR = (histCount >= 3) ? median3 (histR[0], histR[1], histR[2]) : dR;

        micSignalOk = true;
        filteredDelayL = medL;
        filteredDelayR = medR;
        liveDelayLRMs = (medR - medL) * 1000.0 / sampleRate;

        float rawX = 0.0f, rawY = 0.0f;
        if (hasCenterRef)
        {
            const double dLcm = (medL - refDelayL) / sampleRate * 34300.0;
            const double dRcm = (medR - refDelayR) / sampleRate * 34300.0;
            // Triangulo equilatero (60 grados): X = dL - dR, Y = (dL + dR) / sqrt(3)
            rawX = (float) ((dLcm - dRcm) / 30.0);
            rawY = (float) ((dLcm + dRcm) / (1.7320508 * 30.0));
        }
        else
        {
            const double diffCm = (medL - medR) / sampleRate * 34300.0;
            rawX = (float) (diffCm / 30.0);
            rawY = 0.0f;
        }

        // Rechazo de saltos bruscos irreales (> 36 cm en un solo frame)
        const float jump = std::hypot (rawX - micNormX, rawY - micNormY);
        if (jump > 1.2f && outlierStreak < 2)
        {
            ++outlierStreak;
            return;
        }
        outlierStreak = 0;

        // Zona muerta sutil (~0.75 cm) + suavizado EMA firme para evitar temblor
        if (jump > 0.025f)
        {
            const float alpha = 0.24f;
            micNormX = micNormX * (1.0f - alpha) + rawX * alpha;
            micNormY = micNormY * (1.0f - alpha) + rawY * alpha;
        }

        // Zona objetivo con histeresis (entra a ~9.5 cm, sale a ~12.5 cm)
        const int done = (int) left.size();
        if (hasCenterRef && done < numPoints)
        {
            const float tx = spots[done].heightOnly ? 0.0f : spots[done].x;
            const float ty = spots[done].heightOnly ? 0.0f : spots[done].y;
            const float dist = std::hypot (micNormX - tx, micNormY - ty);
            const float threshold = micInTargetZone ? 0.42f : 0.32f;
            micInTargetZone = (dist <= threshold);
        }
        else
        {
            micInTargetZone = false;
        }
    }

    void updateAutoMeasureTimer()
    {
        if (mode.load() == tracking && hasCenterRef && micSignalOk && micInTargetZone
            && autoMeasureButton.getToggleState() && (int) left.size() < numPoints)
        {
            const double now = juce::Time::getMillisecondCounterHiRes();
            if (inZoneStartMs <= 0.0)
                inZoneStartMs = now;

            const double elapsed = now - inZoneStartMs;
            autoHoldProgress = (float) juce::jlimit (0.0, 1.0, elapsed / autoHoldMs);

            if (elapsed >= autoHoldMs)
            {
                inZoneStartMs = 0.0;
                autoHoldProgress = 0.0f;
                startMeasurement();
            }
        }
        else
        {
            inZoneStartMs = 0.0;
            autoHoldProgress = 0.0f;
        }
    }

    void startMeasurement()
    {
        const int m = mode.load();
        if (m == sweeping || m == countdown) return;
        auto* device = devices.getCurrentAudioDevice();
        if (device == nullptr || device->getActiveInputChannels().isZero()
            || device->getActiveOutputChannels().countNumberOfSetBits() < 2)
        {
            say ("Activa 1 entrada y 2 salidas en CONFIGURACION DE AUDIO.");
            return;
        }
        if ((int) left.size() >= numPoints) { say ("Ya estan los 9 puntos. Pulsa GUARDAR PERFIL."); return; }

        resumeTrackingAfterMeasure = trackButton.getToggleState();
        noiseButton.setToggleState (false, juce::dontSendNotification);
        mode = idle;
        {
            const juce::ScopedLock sl (devices.getAudioCallbackLock());
            sampleRate = device->getCurrentSampleRate();
            sweep = cyber::makeSweep (sampleRate, sweepSeconds, 0.25);
            lead = (size_t) (sampleRate * 0.5);
            segment = lead + sweep.size() + (size_t) (sampleRate * 1.5);
            record.assign (segment * 2, 0.0f);
            position = 0;
            clipped = false;
            micIndex = micChannel.getSelectedId() - 1;

            countdownTotalSamples = (size_t) (sampleRate * countdownSecs);
            countdownPos = 0;
            countdownDisplaySec = countdownSecs;
            mode = countdown;
        }
        say ("Cuenta regresiva de 5 s... suelta el mouse (pulsa MEDIR PUNTO para cancelar).");
    }

    void finishMeasurement()
    {
        mode = idle;
        const auto mid = record.begin() + (long) segment;
        const std::vector<float> recL (record.begin(), mid), recR (mid, record.end());
        float peakL = 0.0f, peakR = 0.0f;
        for (float v : recL) peakL = juce::jmax (peakL, std::abs (v));
        for (float v : recR) peakR = juce::jmax (peakR, std::abs (v));

        if (clipped) { say ("El microfono saturo. Baja ganancia y repite este punto."); return; }
        if (juce::jmin (peakL, peakR) < 0.01f)
        {
            say ("Senal muy baja. Revisa +48V, entrada y volumen, y repite.");
            return;
        }
        const auto a = cyber::analyseSweep (recL, sweep, sampleRate);
        const auto b = cyber::analyseSweep (recR, sweep, sampleRate);
        if (juce::jmin (a.snrDb, b.snrDb) < 30.0)
        {
            say ("Ruido detectado o senal debil. Repite este punto.");
            return;
        }
        left.push_back (a.power);
        right.push_back (b.power);

        const double delayMs = (double) ((long long) b.peakSample - (long long) a.peakSample) * 1000.0 / sampleRate;
        pointDelaysMs.push_back (delayMs);
        updatePreviewProfile();

        if ((int) left.size() < numPoints)
        {
            say ("Punto " + juce::String ((int) left.size()) + " listo (Retardo L/R: "
                 + juce::String (delayMs, 2) + " ms). Ve al siguiente punto.");
            if (resumeTrackingAfterMeasure)
            {
                trackButton.setToggleState (true, juce::dontSendNotification);
                toggleTracking();
            }
        }
        else
        {
            trackButton.setToggleState (false, juce::dontSendNotification);
            say ("Medicion completa (9/9). Pulsa GUARDAR PERFIL.");
        }
    }

    cyber::Profile buildProfile() const
    {
        cyber::Profile p;
        if (left.empty()) return p;
        p.freq = cyber::makeGrid();
        for (size_t i = 0; i < p.freq.size(); ++i)
        {
            double l = 0.0, r = 0.0;
            for (size_t n = 0; n < left.size(); ++n) { l += left[n][i]; r += right[n][i]; }
            const double cal = cyber::interp (micFreq, micDb, p.freq[i]);
            p.left.push_back (10.0 * std::log10 (l / (double) left.size() + 1.0e-20) - cal);
            p.right.push_back (10.0 * std::log10 (r / (double) right.size() + 1.0e-20) - cal);
        }
        if (! pointDelaysMs.empty())
            p.delayLRMs = pointDelaysMs.front();
        cyber::normalise (p);
        return p;
    }

    void updatePreviewProfile()
    {
        previewProfile = buildProfile();
        repaint();
    }

    void saveProfile()
    {
        const int m = mode.load();
        if (m == sweeping || m == countdown) return;
        if ((int) left.size() < minPoints) { say ("Mide al menos 3 puntos (recomendado: 9)."); return; }
        const auto content = juce::String (cyber::writeProfile (buildProfile()));
        chooser = std::make_unique<juce::FileChooser> ("Guardar perfil",
            juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Mis monitores.cybercal"),
            "*.cybercal");
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                                  | juce::FileBrowserComponent::warnAboutOverwriting,
            [this, content] (const juce::FileChooser& fc)
            {
                auto f = fc.getResult();
                if (f == juce::File()) return;
                f = f.withFileExtension ("cybercal");
                say (f.replaceWithText (content) ? "Guardado: " + f.getFileName() + ". Cargalo en REAPER."
                                                 : juce::String ("No se pudo guardar el archivo."));
            });
    }

    void loadMicCalibration()
    {
        chooser = std::make_unique<juce::FileChooser> ("Calibracion del microfono", juce::File(), "*.txt;*.cal;*.csv");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [this] (const juce::FileChooser& fc)
            {
                const auto f = fc.getResult();
                if (! f.existsAsFile()) return;
                juce::StringArray lines;
                f.readLines (lines);
                std::vector<double> freqs, dbs;
                for (const auto& line : lines)
                {
                    const auto trimmed = line.trimStart();
                    if (trimmed.isEmpty() || ! juce::CharacterFunctions::isDigit (trimmed[0])) continue;
                    const auto v = cyber::numbersIn (line.toStdString());
                    if (v.size() >= 2 && (freqs.empty() || v[0] > freqs.back()))
                    {
                        freqs.push_back (v[0]);
                        dbs.push_back (v[1]);
                    }
                }
                if (freqs.size() < 8) { say ("Ese archivo no parece una calibracion valida."); return; }
                const double ref = cyber::interp (freqs, dbs, 1000.0);
                for (auto& d : dbs) d -= ref;
                micFreq = freqs;
                micDb = dbs;
                updatePreviewProfile();
                say ("Calibracion cargada: " + f.getFileName());
            });
    }

    void audioDeviceIOCallbackWithContext (const float* const* in, int numIn, float* const* out, int numOut,
                                           int numSamples, const juce::AudioIODeviceCallbackContext&) override
    {
        for (int c = 0; c < numOut; ++c)
            juce::FloatVectorOperations::clear (out[c], numSamples);

        const float* mic = numIn > 0 ? in[juce::jmin (micIndex.load(), numIn - 1)] : nullptr;
        float peak = 0.0f;
        const int m = mode.load();
        const float cGain = clickGain.load();

        for (int i = 0; i < numSamples; ++i)
        {
            const float x = mic != nullptr ? mic[i] : 0.0f;
            peak = juce::jmax (peak, std::abs (x));

            if (m == noise && numOut >= 2)
            {
                const float white1 = random.nextFloat() * 2.0f - 1.0f;
                b0 = 0.99765f * b0 + white1 * 0.0990460f;
                b1 = 0.96300f * b1 + white1 * 0.2965164f;
                b2 = 0.57000f * b2 + white1 * 1.0526913f;
                out[0][i] = out[1][i] = (b0 + b1 + b2 + white1 * 0.1848f) * 0.04f;
            }
            else if (m == tracking && numOut >= 2 && trackWindow > 0)
            {
                const size_t totalWin = trackWindow * 2;
                const size_t ch = trackPos < trackWindow ? 0 : 1;
                const size_t t = trackPos % trackWindow;
                if (t < trackChirp.size())
                    out[ch][i] = juce::jlimit (-0.95f, 0.95f, trackChirp[t] * cGain);
                if (ch == 0) trackWorkL[t] = x;
                else         trackWorkR[t] = x;

                if (++trackPos >= totalWin)
                {
                    trackPos = 0;
                    const juce::ScopedTryLock tl (trackBufLock);
                    if (tl.isLocked())
                    {
                        std::copy (trackWorkL.begin(), trackWorkL.end(), trackReadyL.begin());
                        std::copy (trackWorkR.begin(), trackWorkR.end(), trackReadyR.begin());
                        trackReady = true;
                    }
                }
            }
            else if (m == countdown && numOut >= 2)
            {
                const size_t srInt = (size_t) juce::jmax (1.0, sampleRate);
                const size_t secIdx = countdownPos / srInt;
                const size_t inSec = countdownPos % srInt;
                const int secLeft = juce::jmax (1, countdownSecs - (int) secIdx);
                countdownDisplaySec = secLeft;

                const size_t beepLen = (size_t) (sampleRate * 0.075);
                if (inSec < beepLen)
                {
                    const double freq = (secLeft == 1) ? 1320.0 : 880.0;
                    const double env = std::sin (cyber::pi * (double) inSec / (double) beepLen);
                    const float s = (float) (std::sin (2.0 * cyber::pi * freq * (double) inSec / sampleRate) * env * 0.08);
                    out[0][i] = out[1][i] = s;
                }

                if (++countdownPos >= countdownTotalSamples)
                {
                    position = 0;
                    mode = sweeping;
                }
            }
            else if (m == sweeping && position < record.size() && numOut >= 2)
            {
                const size_t channel = position / segment, t = position % segment;
                if (t >= lead && t - lead < sweep.size())
                    out[channel][i] = sweep[t - lead];
                record[position++] = x;
                if (std::abs (x) > 0.98f) clipped = true;
                if (position == record.size()) mode = finished;
            }
        }
        level = juce::jmax (peak, level.load() * 0.92f);
    }

    void audioDeviceAboutToStart (juce::AudioIODevice*) override {}
    void audioDeviceStopped() override
    {
        int expected = sweeping;
        mode.compare_exchange_strong (expected, aborted);
        expected = countdown;
        mode.compare_exchange_strong (expected, idle);
    }

    void timerCallback() override
    {
        const int m = mode.load();
        if (m == tracking && trackReady.exchange (false))
            processTrackingFrame();

        updateAutoMeasureTimer();

        if (m == sweeping && ! sweepingNoticeShown)
        {
            sweepingNoticeShown = true;
            say ("Midiendo... quedate quieto. Suena primero L y luego R.");
        }
        else if (m != sweeping)
        {
            sweepingNoticeShown = false;
        }
        if (m == finished) finishMeasurement();
        if (m == aborted) { mode = idle; say ("Cambio el dispositivo de audio. Repite el punto."); }
        repaint();
    }

    CyberLookAndFeel cyberLAF;
    juce::AudioDeviceManager devices;
    std::unique_ptr<juce::AudioDeviceSelectorComponent> selector;
    juce::Viewport selectorViewport;
    juce::ComboBox micChannel;
    juce::Slider clickVolSlider;

    juce::TextButton trackButton       { "RASTREAR MICRO" },
                     setCenterButton   { "FIJAR CENTRO" },
                     autoMeasureButton { "AUTO-MEDIR" },
                     noiseButton       { "PROBAR NIVEL" },
                     calButton         { "CAL. MICROFONO" },
                     measureButton     { "MEDIR PUNTO" },
                     undoButton        { "BORRAR ULTIMO" },
                     saveButton        { "GUARDAR PERFIL" },
                     resetButton       { "REINICIAR" };

    std::unique_ptr<juce::FileChooser> chooser;
    juce::String status;

    // Areas de layout
    juce::Rectangle<int> titleRect, audioPanelRect, trackerPanelRect, measurePanelRect, previewPanelRect;
    juce::Rectangle<int> clickVolLabelRect, meterRect, previewGraphRect, footerRect;
    juce::Rectangle<int> mapHeaderRect, mapPanelRect;

    std::atomic<int> mode { idle }, micIndex { 0 }, countdownDisplaySec { countdownSecs };
    std::atomic<float> level { 0.0f }, clickGain { 1.30f };
    std::atomic<bool> clipped { false }, trackReady { false };

    std::vector<float> sweep, record;
    size_t position = 0, segment = 1, lead = 0;
    size_t countdownTotalSamples = 0, countdownPos = 0;
    double sampleRate = 48000.0;
    juce::Random random;
    float b0 = 0.0f, b1 = 0.0f, b2 = 0.0f;
    bool sweepingNoticeShown = false;
    bool resumeTrackingAfterMeasure = false;

    // Estado del rastreador acustico estabilizado
    std::vector<float> trackChirp, trackWorkL, trackWorkR, trackReadyL, trackReadyR;
    juce::CriticalSection trackBufLock;
    size_t trackWindow = 0, trackPos = 0;
    bool micSignalOk = false, hasCenterRef = false, micInTargetZone = false;
    double filteredDelayL = 0.0, filteredDelayR = 0.0, refDelayL = 0.0, refDelayR = 0.0, liveDelayLRMs = 0.0;
    std::array<double, 3> histL { 0.0, 0.0, 0.0 }, histR { 0.0, 0.0, 0.0 };
    int histCount = 0, outlierStreak = 0;
    float micNormX = 0.0f, micNormY = 0.0f;
    double inZoneStartMs = 0.0;
    float autoHoldProgress = 0.0f;

    std::vector<std::vector<double>> left, right;
    std::vector<double> pointDelaysMs;
    std::vector<double> micFreq, micDb;
    cyber::Profile previewProfile;
};

class MeasureApplication : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override { return "Cyber Room Pro Measure"; }
    const juce::String getApplicationVersion() override { return "3.1.0"; }
    void initialise (const juce::String&) override { window = std::make_unique<Window>(); }
    void shutdown() override { window = nullptr; }

private:
    struct Window : public juce::DocumentWindow
    {
        Window() : DocumentWindow ("Cyber Room Pro Measure v3.1", bgObsidian,
                                   DocumentWindow::allButtons)
        {
            setUsingNativeTitleBar (true);
            setResizable (true, true);
            setResizeLimits (1080, 660, 2560, 1600);
            setContentOwned (new MeasureComponent(), true);
            centreWithSize (getWidth(), getHeight());
            setVisible (true);
        }
        void closeButtonPressed() override { juce::JUCEApplication::getInstance()->systemRequestedQuit(); }
    };
    std::unique_ptr<Window> window;
};

START_JUCE_APPLICATION (MeasureApplication)

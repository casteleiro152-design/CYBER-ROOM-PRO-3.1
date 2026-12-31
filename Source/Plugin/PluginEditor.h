#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

class CyberLook : public juce::LookAndFeel_V4
{
public:
    CyberLook();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool, bool) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
};

// Selector vertical de 3 posiciones para Phase Mode
class PhaseSwitch : public juce::Component
{
public:
    explicit PhaseSwitch (juce::RangedAudioParameter&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
private:
    int index = 0;
    juce::ParameterAttachment attachment;
};

// Todo se dibuja en un lienzo de 1280 x 720 y se escala completo con nitidez HiDPI
class CyberCanvas : public juce::Component, private juce::Timer
{
public:
    explicit CyberCanvas (CyberRoomProcessor&);
    void paint (juce::Graphics&) override;
private:
    void timerCallback() override { repaint(); }
    void drawGraph (juce::Graphics&, const CyberRoomProcessor::Curves&);
    void drawMeters (juce::Graphics&, const CyberRoomProcessor::Curves&);
    void chooseProfile();
    void updateModeButtons();

    CyberRoomProcessor& processor;
    juce::Slider bass, mid, air, mix, translation;
    std::unique_ptr<PhaseSwitch> phase;
    juce::ToggleButton safe, mono, swap, align;
    juce::TextButton modeMonitors { "MONITORES (Archivo .cybercal)" },
                     modeHeadphones { "AURICULARES (ATH-M40x Preset)" },
                     load { "CARGAR PERFIL" },
                     bypass { "BYPASS" };
    std::unique_ptr<juce::FileChooser> chooser;
    juce::String message;

    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::vector<std::unique_ptr<SA>> sliderLinks;
    std::vector<std::unique_ptr<BA>> buttonLinks;
};

class CyberRoomEditor : public juce::AudioProcessorEditor
{
public:
    explicit CyberRoomEditor (CyberRoomProcessor&);
    ~CyberRoomEditor() override;
    void resized() override;
private:
    CyberLook look;
    CyberCanvas canvas;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CyberRoomEditor)
};

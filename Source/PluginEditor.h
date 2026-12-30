#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include "PluginProcessor.h"

#include <array>
#include <memory>

//==============================================================================
class DreamcoreLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    DreamcoreLookAndFeel();

    void drawRotarySlider (juce::Graphics& g,
                           int x, int y, int width, int height,
                           float sliderPosProportional,
                           float rotaryStartAngle,
                           float rotaryEndAngle,
                           juce::Slider& slider) override;

    void drawComboBox (juce::Graphics& g,
                       int width, int height,
                       bool isButtonDown,
                       int buttonX, int buttonY,
                       int buttonW, int buttonH,
                       juce::ComboBox& box) override;

    void drawToggleButton (juce::Graphics& g,
                           juce::ToggleButton& button,
                           bool shouldDrawButtonAsHighlighted,
                           bool shouldDrawButtonAsDown) override;

    juce::Font getComboBoxFont (juce::ComboBox& box) override;
};

//==============================================================================
class NachtvoxAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                           private juce::Timer
{
public:
    explicit NachtvoxAudioProcessorEditor (NachtvoxAudioProcessor& processor);
    ~NachtvoxAudioProcessorEditor() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    struct SmokePuff
    {
        float x = 0.0f;
        float y = 0.0f;
        float radius = 12.0f;
        float vx = 0.0f;
        float vy = 0.0f;
        float alpha = 0.25f;
        float life = 0.0f;
        float maxLife = 4.0f;
        bool isCyan = false;
    };

    struct ElixirBubble
    {
        float x = 0.0f;
        float y = 0.0f;
        float radius = 4.0f;
        float vy = 0.0f;
        float phase = 0.0f;
        float life = 0.0f;
        float maxLife = 3.0f;
    };

    struct StarMote
    {
        float x = 0.0f;
        float y = 0.0f;
        float size = 1.5f;
        float phase = 0.0f;
        float speed = 1.0f;
    };

    struct KnobUnit
    {
        juce::Slider slider;
        juce::Label titleLabel;
        juce::Label valueLabel;
        juce::Colour accentColour;
        juce::String suffix;
        bool isDb = false;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    void timerCallback() override;
    void setupKnob (KnobUnit& unit,
                    const juce::String& paramId,
                    const juce::String& displayName,
                    juce::Colour accent,
                    const juce::String& suffix,
                    bool isDb,
                    bool isSmall);
    void updateValueLabel (KnobUnit& unit);
    void drawMeterBar (juce::Graphics& g,
                       juce::Rectangle<float> bounds,
                       float levelL,
                       float levelR,
                       const juce::String& title,
                       juce::Colour topColour,
                       juce::Colour bottomColour) const;
    void initParticles();
    void respawnSmoke (SmokePuff& p, bool randomStart);
    void respawnBubble (ElixirBubble& b, bool randomStart);

    NachtvoxAudioProcessor& audioProcessor;
    DreamcoreLookAndFeel dreamLookAndFeel;

    juce::Image bgImage;
    juce::Image dwarfIdleImage;
    juce::Image dwarfInhaleImage;
    juce::Image dwarfExhaleImage;
    juce::Image iconImage;

    juce::ComboBox presetBox;
    juce::ToggleButton bypassButton;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;

    KnobUnit cleanKnob;
    KnobUnit driveKnob;
    KnobUnit smashKnob;
    KnobUnit airKnob;
    KnobUnit doubleKnob;
    KnobUnit spaceKnob;
    KnobUnit mixKnob;
    KnobUnit outputKnob;

    // Layout rects cached for paint()
    juce::Rectangle<float> headerBounds;
    juce::Rectangle<float> heroBounds;
    juce::Rectangle<float> dockBounds;
    juce::Rectangle<float> inMeterBounds;
    juce::Rectangle<float> outMeterBounds;
    juce::Rectangle<float> grBarBounds;
    juce::Rectangle<float> duckPillBounds;

    // Animated puffing / smoke cycle
    float dispInL = 0.0f;
    float dispInR = 0.0f;
    float dispOutL = 0.0f;
    float dispOutR = 0.0f;
    float dispGrDb = 0.0f;
    float dispDuck = 0.0f;
    float animTime = 0.0f;
    float puffPhase = 0.0f;      // 0..1 loop: idle -> inhale -> hold -> exhale
    float lastExhaleSpawn = 0.0f;

    std::array<SmokePuff, 28> smokePuffs;
    std::array<ElixirBubble, 12> elixirBubbles;
    std::array<StarMote, 32> stars;
    juce::Random rng;

    void spawnExhaleBurst (int count);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NachtvoxAudioProcessorEditor)
};

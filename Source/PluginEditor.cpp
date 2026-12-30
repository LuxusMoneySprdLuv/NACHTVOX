#include "PluginEditor.h"

#include "BinaryData.h"

#include <cmath>

namespace
{
constexpr int kEditorWidth  = 960;
constexpr int kEditorHeight = 620;

const juce::Colour kBgDeep     { 0xFF0A0514 };
const juce::Colour kPlumGlass  { 0xCC160C2B };
const juce::Colour kPlumBorder { 0x66B07CFF };
const juce::Colour kTextBright { 0xFFF3ECFF };
const juce::Colour kTextMuted  { 0xFFA997CE };
const juce::Colour kVioletGlow { 0xFF9F5BFF };
const juce::Colour kCyanGlow   { 0xFF5AEBFF };
const juce::Colour kPinkGlow   { 0xFFFF6EC7 };
const juce::Colour kAmberGlow  { 0xFFFFB86C };

float linearToMeterNorm (float linear) noexcept
{
    if (linear <= 0.0001f)
        return 0.0f;
    const float db = juce::Decibels::gainToDecibels (linear, -60.0f);
    return juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f);
}

juce::Colour getKnobAccent (const juce::Slider& slider)
{
    const auto argb = slider.getProperties().getWithDefault ("accentColour",
                                                             static_cast<juce::int64> (kVioletGlow.getARGB()));
    return juce::Colour (static_cast<juce::uint32> (static_cast<juce::int64> (argb)));
}
} // namespace

//==============================================================================
DreamcoreLookAndFeel::DreamcoreLookAndFeel()
{
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xF2150B29));
    setColour (juce::PopupMenu::textColourId, kTextBright);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xFF592A9E));
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xAA1B0E36));
    setColour (juce::ComboBox::textColourId, kTextBright);
    setColour (juce::ComboBox::outlineColourId, kPlumBorder);
    setColour (juce::ComboBox::arrowColourId, kCyanGlow);
}

void DreamcoreLookAndFeel::drawRotarySlider (juce::Graphics& g,
                                             int x, int y, int width, int height,
                                             float sliderPosProportional,
                                             float rotaryStartAngle,
                                             float rotaryEndAngle,
                                             juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<float> (static_cast<float> (x),
                                                static_cast<float> (y),
                                                static_cast<float> (width),
                                                static_cast<float> (height)).reduced (4.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);
    const auto accent = getKnobAccent (slider);
    const bool activeHover = slider.isMouseOverOrDragging();

    // Outer ambient dream halo
    {
        const float haloRadius = radius * (activeHover ? 1.18f : 1.08f);
        juce::ColourGradient halo (accent.withAlpha (activeHover ? 0.34f : 0.18f),
                                   centre.x, centre.y,
                                   accent.withAlpha (0.0f),
                                   centre.x + haloRadius, centre.y,
                                   true);
        g.setGradientFill (halo);
        g.fillEllipse (centre.x - haloRadius, centre.y - haloRadius, haloRadius * 2.0f, haloRadius * 2.0f);
    }

    // Track arc
    const float arcRadius = radius * 0.88f;
    const float arcThickness = juce::jmax (3.0f, radius * 0.13f);
    juce::Path trackArc;
    trackArc.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (juce::Colour (0x552E1C52));
    g.strokePath (trackArc, juce::PathStrokeType (arcThickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Active glowing potion arc
    if (sliderPosProportional > 0.002f)
    {
        juce::Path valArc;
        valArc.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, rotaryStartAngle, angle, true);

        g.setColour (accent.withAlpha (0.35f));
        g.strokePath (valArc, juce::PathStrokeType (arcThickness * 2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        g.setColour (accent);
        g.strokePath (valArc, juce::PathStrokeType (arcThickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Inner obsidian potion cap
    const float capRadius = radius * 0.68f;
    juce::ColourGradient capGrad (juce::Colour (0xFF332059),
                                  centre.x, centre.y - capRadius,
                                  juce::Colour (0xFF120A24),
                                  centre.x, centre.y + capRadius,
                                  false);
    g.setGradientFill (capGrad);
    g.fillEllipse (centre.x - capRadius, centre.y - capRadius, capRadius * 2.0f, capRadius * 2.0f);

    // Metallic rim
    g.setColour (activeHover ? accent.brighter (0.3f) : accent.withAlpha (0.45f));
    g.drawEllipse (centre.x - capRadius, centre.y - capRadius, capRadius * 2.0f, capRadius * 2.0f, 1.3f);

    // Inner subtle ring
    const float innerR = capRadius * 0.72f;
    g.setColour (juce::Colour (0x28FFFFFF));
    g.drawEllipse (centre.x - innerR, centre.y - innerR, innerR * 2.0f, innerR * 2.0f, 0.9f);

    // Pointer dot & line
    const float pLen = capRadius * 0.64f;
    const float px = centre.x + std::sin (angle) * pLen;
    const float py = centre.y - std::cos (angle) * pLen;

    g.setColour (accent.brighter (0.45f));
    g.drawLine (centre.x + std::sin (angle) * (capRadius * 0.22f),
                centre.y - std::cos (angle) * (capRadius * 0.22f),
                px, py,
                juce::jmax (1.8f, radius * 0.065f));

    g.setColour (juce::Colours::white.withAlpha (0.95f));
    const float dotR = juce::jmax (2.2f, radius * 0.075f);
    g.fillEllipse (px - dotR, py - dotR, dotR * 2.0f, dotR * 2.0f);
}

void DreamcoreLookAndFeel::drawComboBox (juce::Graphics& g,
                                         int width, int height,
                                         bool isButtonDown,
                                         int buttonX, int buttonY,
                                         int buttonW, int buttonH,
                                         juce::ComboBox& box)
{
    juce::ignoreUnused (buttonX, buttonY, buttonW, buttonH);
    const auto r = juce::Rectangle<float> (0.0f, 0.0f, static_cast<float> (width), static_cast<float> (height)).reduced (0.5f);
    g.setColour (isButtonDown ? juce::Colour (0xEE2B1654) : juce::Colour (0xBB190D33));
    g.fillRoundedRectangle (r, 8.0f);

    g.setColour (box.hasKeyboardFocus (true) ? kCyanGlow.withAlpha (0.85f) : kPlumBorder);
    g.drawRoundedRectangle (r, 8.0f, 1.1f);

    const float cx = static_cast<float> (width) - 15.0f;
    const float cy = static_cast<float> (height) * 0.5f;
    juce::Path arrow;
    arrow.startNewSubPath (cx - 4.5f, cy - 2.0f);
    arrow.lineTo (cx, cy + 3.0f);
    arrow.lineTo (cx + 4.5f, cy - 2.0f);
    g.setColour (kCyanGlow.withAlpha (0.9f));
    g.strokePath (arrow, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void DreamcoreLookAndFeel::drawToggleButton (juce::Graphics& g,
                                             juce::ToggleButton& button,
                                             bool shouldDrawButtonAsHighlighted,
                                             bool shouldDrawButtonAsDown)
{
    juce::ignoreUnused (shouldDrawButtonAsDown);
    const auto r = button.getLocalBounds().toFloat().reduced (1.0f);
    const bool bypassed = button.getToggleState();

    const juce::Colour bg = bypassed
        ? juce::Colour (0xDD5A183D)
        : (shouldDrawButtonAsHighlighted ? juce::Colour (0xCC2C1A52) : juce::Colour (0xAA190E30));
    const juce::Colour border = bypassed ? kPinkGlow : juce::Colour (0x6678E8FF);

    if (bypassed)
    {
        g.setColour (kPinkGlow.withAlpha (0.28f));
        g.fillRoundedRectangle (r.expanded (2.0f), 10.0f);
    }

    g.setColour (bg);
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (border);
    g.drawRoundedRectangle (r, 8.0f, 1.2f);

    // Status LED dot
    const float dotR = 3.6f;
    const float dotX = r.getX() + 13.0f;
    const float dotY = r.getCentreY();
    g.setColour (bypassed ? kPinkGlow : kCyanGlow);
    g.fillEllipse (dotX - dotR, dotY - dotR, dotR * 2.0f, dotR * 2.0f);

    g.setColour (bypassed ? juce::Colour (0xFFFFD8EE) : kTextBright);
    g.setFont (juce::Font (juce::FontOptions (11.5f).withStyle ("Bold")));
    g.drawText (bypassed ? "BYPASSED" : "ACTIVE",
                r.withTrimmedLeft (20.0f).withTrimmedRight (6.0f),
                juce::Justification::centred,
                false);
}

juce::Font DreamcoreLookAndFeel::getComboBoxFont (juce::ComboBox&)
{
    return juce::Font (juce::FontOptions (12.5f).withStyle ("Bold"));
}

//==============================================================================
NachtvoxAudioProcessorEditor::NachtvoxAudioProcessorEditor (NachtvoxAudioProcessor& processor)
    : AudioProcessorEditor (&processor),
      audioProcessor (processor)
{
    setLookAndFeel (&dreamLookAndFeel);

    // Load embedded dreamcore PNG assets from BinaryData (3-frame pixel-locked smoking wizard loop)
    bgImage          = juce::ImageCache::getFromMemory (NachtvoxBinaryData::dreamcore_bg_png,
                                                        NachtvoxBinaryData::dreamcore_bg_pngSize);
    dwarfIdleImage   = juce::ImageCache::getFromMemory (NachtvoxBinaryData::wizard_dwarf_png,
                                                        NachtvoxBinaryData::wizard_dwarf_pngSize);
    dwarfInhaleImage = juce::ImageCache::getFromMemory (NachtvoxBinaryData::wizard_dwarf_inhale_png,
                                                        NachtvoxBinaryData::wizard_dwarf_inhale_pngSize);
    dwarfExhaleImage = juce::ImageCache::getFromMemory (NachtvoxBinaryData::wizard_dwarf_exhale_png,
                                                        NachtvoxBinaryData::wizard_dwarf_exhale_pngSize);
    iconImage        = juce::ImageCache::getFromMemory (NachtvoxBinaryData::potion_icon_png,
                                                        NachtvoxBinaryData::potion_icon_pngSize);

    // Preset ComboBox
    for (int i = 0; i < audioProcessor.getNumPrograms(); ++i)
        presetBox.addItem (audioProcessor.getProgramName (i), i + 1);
    presetBox.setSelectedId (audioProcessor.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0 && idx < audioProcessor.getNumPrograms())
            audioProcessor.applyPreset (idx);
    };
    addAndMakeVisible (presetBox);

    // Bypass toggle
    bypassButton.setButtonText ("ACTIVE");
    addAndMakeVisible (bypassButton);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        audioProcessor.apvts, "bypass", bypassButton);

    // Main 6 vocal alchemy knobs
    setupKnob (cleanKnob,  "clean",     "CLEAN",  juce::Colour (0xFF5AEBFF), "%",  false, false);
    setupKnob (driveKnob,  "drive",     "DRIVE",  kAmberGlow,                "%",  false, false);
    setupKnob (smashKnob,  "smash",     "SMASH",  kVioletGlow,               "%",  false, false);
    setupKnob (airKnob,    "air",       "AIR",    juce::Colour (0xFF8BE9FD), "%",  false, false);
    setupKnob (doubleKnob, "double_fx", "DOUBLE", kPinkGlow,                 "%",  false, false);
    setupKnob (spaceKnob,  "space",     "SPACE",  juce::Colour (0xFF9B7BFF), "%",  false, false);

    // Master strip knobs
    setupKnob (mixKnob,    "mix",       "MIX",    juce::Colour (0xFFD8B8FF), "%",  false, true);
    setupKnob (outputKnob, "output_db", "OUTPUT", juce::Colour (0xFFFF79C6), "dB", true,  true);

    initParticles();

    setSize (kEditorWidth, kEditorHeight);
    startTimerHz (30);
}

NachtvoxAudioProcessorEditor::~NachtvoxAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void NachtvoxAudioProcessorEditor::setupKnob (KnobUnit& unit,
                                              const juce::String& paramId,
                                              const juce::String& displayName,
                                              juce::Colour accent,
                                              const juce::String& suffix,
                                              bool isDb,
                                              bool isSmall)
{
    unit.accentColour = accent;
    unit.suffix = suffix;
    unit.isDb = isDb;

    unit.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    unit.slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    unit.slider.setDoubleClickReturnValue (true, isDb ? 0.0 : (paramId == "mix" ? 85.0 : 30.0));
    unit.slider.getProperties().set ("accentColour", static_cast<juce::int64> (accent.getARGB()));
    unit.slider.onValueChange = [this, &unit] { updateValueLabel (unit); };
    addAndMakeVisible (unit.slider);

    unit.titleLabel.setText (displayName, juce::dontSendNotification);
    unit.titleLabel.setJustificationType (juce::Justification::centred);
    unit.titleLabel.setColour (juce::Label::textColourId, accent.interpolatedWith (kTextBright, 0.45f));
    unit.titleLabel.setFont (juce::Font (juce::FontOptions (isSmall ? 10.5f : 11.5f).withStyle ("Bold")));
    addAndMakeVisible (unit.titleLabel);

    unit.valueLabel.setJustificationType (juce::Justification::centred);
    unit.valueLabel.setColour (juce::Label::textColourId, kTextMuted);
    unit.valueLabel.setFont (juce::Font (juce::FontOptions (isSmall ? 10.5f : 11.0f)));
    addAndMakeVisible (unit.valueLabel);

    unit.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.apvts, paramId, unit.slider);

    updateValueLabel (unit);
}

void NachtvoxAudioProcessorEditor::updateValueLabel (KnobUnit& unit)
{
    const double v = unit.slider.getValue();
    juce::String txt;
    if (unit.isDb)
        txt = (v > 0.05 ? "+" : "") + juce::String (v, 1) + " dB";
    else
        txt = juce::String (juce::roundToInt (v)) + unit.suffix;
    unit.valueLabel.setText (txt, juce::dontSendNotification);
}

void NachtvoxAudioProcessorEditor::initParticles()
{
    for (auto& s : stars)
    {
        s.x = rng.nextFloat();
        s.y = rng.nextFloat() * 0.78f;
        s.size = 0.8f + rng.nextFloat() * 2.1f;
        s.phase = rng.nextFloat() * juce::MathConstants<float>::twoPi;
        s.speed = 1.2f + rng.nextFloat() * 2.5f;
    }

    for (auto& p : smokePuffs)
        respawnSmoke (p, true);

    for (auto& b : elixirBubbles)
        respawnBubble (b, true);
}

void NachtvoxAudioProcessorEditor::respawnSmoke (SmokePuff& p, bool randomStart)
{
    p.life = randomStart ? rng.nextFloat() * 3.8f : 0.0f;
    p.maxLife = 3.2f + rng.nextFloat() * 2.4f;
    // Tip of the herbal cone in normalized hero coords
    p.x = 0.77f + (rng.nextFloat() - 0.5f) * 0.04f;
    p.y = 0.34f - (randomStart ? rng.nextFloat() * 0.25f : 0.0f);
    p.vx = 0.010f + (rng.nextFloat() - 0.35f) * 0.028f;
    p.vy = -0.055f - rng.nextFloat() * 0.045f;
    p.radius = 12.0f + rng.nextFloat() * 18.0f;
    p.alpha = 0.11f + rng.nextFloat() * 0.14f;
    p.isCyan = rng.nextBool();
}

void NachtvoxAudioProcessorEditor::spawnExhaleBurst (int count)
{
    int spawned = 0;
    for (auto& p : smokePuffs)
    {
        if (spawned >= count)
            break;
        if (p.life > p.maxLife * 0.55f || spawned < 3)
        {
            p.life = 0.0f;
            p.maxLife = 2.6f + rng.nextFloat() * 1.9f;
            // Exhale cloud starts right around his mouth & mustache
            p.x = 0.56f + (rng.nextFloat() - 0.5f) * 0.05f;
            p.y = 0.40f + (rng.nextFloat() - 0.5f) * 0.03f;
            p.vx = 0.025f + rng.nextFloat() * 0.055f;
            p.vy = -0.045f - rng.nextFloat() * 0.045f;
            p.radius = 16.0f + rng.nextFloat() * 16.0f;
            p.alpha = 0.20f + rng.nextFloat() * 0.16f;
            p.isCyan = (spawned % 2 == 0);
            ++spawned;
        }
    }
}

void NachtvoxAudioProcessorEditor::respawnBubble (ElixirBubble& b, bool randomStart)
{
    b.life = randomStart ? rng.nextFloat() * 2.5f : 0.0f;
    b.maxLife = 2.0f + rng.nextFloat() * 1.8f;
    b.x = 0.22f + (rng.nextFloat() - 0.5f) * 0.09f;
    b.y = 0.36f - (randomStart ? rng.nextFloat() * 0.18f : 0.0f);
    b.radius = 2.2f + rng.nextFloat() * 4.8f;
    b.vy = -0.05f - rng.nextFloat() * 0.045f;
    b.phase = rng.nextFloat() * juce::MathConstants<float>::twoPi;
}

void NachtvoxAudioProcessorEditor::timerCallback()
{
    constexpr float dt = 1.0f / 30.0f;
    animTime += dt;

    // 7.2 second relaxed puffing cycle:
    // 0.00..0.38 = chill idle, 0.38..0.60 = inhale & ember glow, 0.60..0.72 = hold, 0.72..1.00 = exhale cloud
    puffPhase = std::fmod (animTime / 7.2f, 1.0f);
    if (puffPhase >= 0.72f && puffPhase <= 0.92f && (animTime - lastExhaleSpawn) > 0.16f)
    {
        spawnExhaleBurst (4);
        lastExhaleSpawn = animTime;
    }

    // Smooth lock-free telemetry meters
    const float rawInL  = linearToMeterNorm (audioProcessor.inputLevelL.load (std::memory_order_relaxed));
    const float rawInR  = linearToMeterNorm (audioProcessor.inputLevelR.load (std::memory_order_relaxed));
    const float rawOutL = linearToMeterNorm (audioProcessor.outputLevelL.load (std::memory_order_relaxed));
    const float rawOutR = linearToMeterNorm (audioProcessor.outputLevelR.load (std::memory_order_relaxed));
    const float rawGr   = audioProcessor.gainReductionDb.load (std::memory_order_relaxed);
    const float rawDuck = audioProcessor.duckAmount.load (std::memory_order_relaxed);

    auto smoothBallistic = [] (float current, float target, float attack, float release) noexcept
    {
        const float c = target > current ? attack : release;
        return current + (target - current) * c;
    };

    dispInL  = smoothBallistic (dispInL,  rawInL,  0.65f, 0.14f);
    dispInR  = smoothBallistic (dispInR,  rawInR,  0.65f, 0.14f);
    dispOutL = smoothBallistic (dispOutL, rawOutL, 0.65f, 0.14f);
    dispOutR = smoothBallistic (dispOutR, rawOutR, 0.65f, 0.14f);
    dispGrDb = smoothBallistic (dispGrDb, juce::jlimit (0.0f, 18.0f, rawGr), 0.55f, 0.15f);
    dispDuck = smoothBallistic (dispDuck, juce::jlimit (0.0f, 1.0f, rawDuck), 0.45f, 0.16f);

    // Sync preset combo if changed from DAW automation
    const int currentProgram = audioProcessor.getCurrentProgram();
    if (presetBox.getSelectedId() != currentProgram + 1)
        presetBox.setSelectedId (currentProgram + 1, juce::dontSendNotification);

    // Animate smoke & elixir bubbles
    for (auto& p : smokePuffs)
    {
        p.life += dt;
        if (p.life >= p.maxLife)
            respawnSmoke (p, false);
        p.x += (p.vx + std::sin (animTime * 1.4f + p.y * 10.0f) * 0.008f) * dt;
        p.y += p.vy * dt;
        p.radius += 5.5f * dt;
    }

    for (auto& b : elixirBubbles)
    {
        b.life += dt;
        if (b.life >= b.maxLife)
            respawnBubble (b, false);
        b.y += b.vy * dt;
        b.x += std::sin (animTime * 2.8f + b.phase) * 0.009f * dt;
    }

    repaint();
}

void NachtvoxAudioProcessorEditor::drawMeterBar (juce::Graphics& g,
                                                 juce::Rectangle<float> bounds,
                                                 float levelL,
                                                 float levelR,
                                                 const juce::String& title,
                                                 juce::Colour topColour,
                                                 juce::Colour bottomColour) const
{
    // Glass housing
    g.setColour (juce::Colour (0xAA120922));
    g.fillRoundedRectangle (bounds, 8.0f);
    g.setColour (juce::Colour (0x44B07CFF));
    g.drawRoundedRectangle (bounds, 8.0f, 1.0f);

    const auto titleArea = bounds.withHeight (20.0f);
    g.setColour (kTextMuted);
    g.setFont (juce::Font (juce::FontOptions (10.0f).withStyle ("Bold")));
    g.drawText (title, titleArea, juce::Justification::centred, false);

    const auto barZone = bounds.withTrimmedTop (22.0f).withTrimmedBottom (10.0f).reduced (7.0f, 0.0f);
    const float gap = 4.0f;
    const float barW = (barZone.getWidth() - gap) * 0.5f;

    const auto leftBar  = juce::Rectangle<float> (barZone.getX(), barZone.getY(), barW, barZone.getHeight());
    const auto rightBar = juce::Rectangle<float> (barZone.getX() + barW + gap, barZone.getY(), barW, barZone.getHeight());

    auto drawSingle = [&] (juce::Rectangle<float> r, float lvl)
    {
        g.setColour (juce::Colour (0x55291A47));
        g.fillRoundedRectangle (r, 3.0f);

        const float fillH = r.getHeight() * juce::jlimit (0.0f, 1.0f, lvl);
        if (fillH > 1.0f)
        {
            const auto fillRect = juce::Rectangle<float> (r.getX(), r.getBottom() - fillH, r.getWidth(), fillH);
            juce::ColourGradient grad (topColour, r.getX(), r.getY(), bottomColour, r.getX(), r.getBottom(), false);
            g.setGradientFill (grad);
            g.fillRoundedRectangle (fillRect, 3.0f);
        }
    };

    drawSingle (leftBar, levelL);
    drawSingle (rightBar, levelR);
}

void NachtvoxAudioProcessorEditor::paint (juce::Graphics& g)
{
    const auto full = getLocalBounds().toFloat();

    // Base deep indigo fill
    g.fillAll (kBgDeep);

    // Dreamcore Roman-arch landscape background
    if (bgImage.isValid())
    {
        g.setOpacity (0.94f);
        g.drawImage (bgImage, full, juce::RectanglePlacement::fillDestination);
        g.setOpacity (1.0f);
    }

    // Subtle animated atmospheric nebula breathing
    const float energy = juce::jmax (dispOutL, dispOutR);
    {
        const float pulse = 0.5f + 0.5f * std::sin (animTime * 1.1f);
        const float auraR = 230.0f + pulse * 26.0f + energy * 90.0f;
        const auto c = heroBounds.getCentre();
        juce::ColourGradient aura (kVioletGlow.withAlpha (0.22f + energy * 0.24f),
                                   c.x, c.y,
                                   juce::Colours::transparentBlack,
                                   c.x + auraR, c.y,
                                   true);
        g.setGradientFill (aura);
        g.fillEllipse (c.x - auraR, c.y - auraR, auraR * 2.0f, auraR * 2.0f);
    }

    // Twinkling dreamcore stars
    for (const auto& s : stars)
    {
        const float tw = 0.25f + 0.75f * (0.5f + 0.5f * std::sin (animTime * s.speed + s.phase));
        const float sx = s.x * full.getWidth();
        const float sy = s.y * full.getHeight();
        g.setColour (kCyanGlow.interpolatedWith (kTextBright, 0.5f).withAlpha (tw * 0.55f));
        g.fillEllipse (sx - s.size * 0.5f, sy - s.size * 0.5f, s.size, s.size);
    }

    // Wizard dwarf centerpiece with 3-frame pixel-locked puffing animation (Idle -> Inhale -> Exhale)
    if (dwarfIdleImage.isValid())
    {
        auto smoothstep = [] (float a, float b, float x) noexcept
        {
            const float t = juce::jlimit (0.0f, 1.0f, (x - a) / (b - a));
            return t * t * (3.0f - 2.0f * t);
        };

        // 7.2 s cycle:
        // 0.00..0.28 = Idle, 0.28..0.40 = fade->Inhale, 0.40..0.58 = Inhale hold,
        // 0.58..0.70 = fade->Exhale, 0.70..0.88 = Exhale cloud, 0.88..1.00 = fade->Idle
        float wInhale = 0.0f;
        float wExhale = 0.0f;
        if (puffPhase >= 0.28f && puffPhase < 0.40f)
            wInhale = smoothstep (0.28f, 0.40f, puffPhase);
        else if (puffPhase >= 0.40f && puffPhase < 0.58f)
            wInhale = 1.0f;
        else if (puffPhase >= 0.58f && puffPhase < 0.70f)
        {
            const float t = smoothstep (0.58f, 0.70f, puffPhase);
            wInhale = 1.0f - t;
            wExhale = t;
        }
        else if (puffPhase >= 0.70f && puffPhase < 0.88f)
            wExhale = 1.0f;
        else if (puffPhase >= 0.88f)
            wExhale = 1.0f - smoothstep (0.88f, 1.00f, puffPhase);

        const float inhaleEnv = wInhale;
        const float exhaleEnv = wExhale;

        const float bobY = std::sin (animTime * 1.35f) * 3.5f - inhaleEnv * 3.0f + exhaleEnv * 2.0f;
        const float breatheScale = 1.0f + inhaleEnv * 0.018f - exhaleEnv * 0.006f;
        const auto scaledHero = heroBounds.withSizeKeepingCentre (heroBounds.getWidth() * breatheScale,
                                                                 heroBounds.getHeight() * breatheScale);
        const auto drawHero = scaledHero.translated (0.0f, bobY);

        juce::Path clipCircle;
        clipCircle.addRoundedRectangle (drawHero.reduced (14.0f), 42.0f);

        g.saveState();
        g.reduceClipRegion (clipCircle);

        // Base Idle layer
        g.setOpacity (1.0f);
        g.drawImage (dwarfIdleImage, drawHero, juce::RectanglePlacement::centred | juce::RectanglePlacement::fillDestination);

        // Crossfaded Inhale layer (joint pressed to lips, squinting shut, bright ember)
        if (wInhale > 0.01f && dwarfInhaleImage.isValid())
        {
            g.setOpacity (wInhale);
            g.drawImage (dwarfInhaleImage, drawHero, juce::RectanglePlacement::centred | juce::RectanglePlacement::fillDestination);
        }

        // Crossfaded Exhale layer (blissful grin, giant swirling lavender-cyan smoke plume)
        if (wExhale > 0.01f && dwarfExhaleImage.isValid())
        {
            g.setOpacity (wExhale);
            g.drawImage (dwarfExhaleImage, drawHero, juce::RectanglePlacement::centred | juce::RectanglePlacement::fillDestination);
        }
        g.setOpacity (1.0f);

        // Animated orange-amber ember flare right on the cone tip during inhale
        if (inhaleEnv > 0.05f)
        {
            const float ex = drawHero.getX() + 0.658f * drawHero.getWidth();
            const float ey = drawHero.getY() + 0.342f * drawHero.getHeight();
            const float emberR = 16.0f + inhaleEnv * 26.0f + std::sin (animTime * 13.0f) * 3.0f;
            const float emberAlpha = 0.25f + inhaleEnv * 0.65f;
            juce::ColourGradient ember (juce::Colour (0xFFFFC15E).withAlpha (emberAlpha),
                                        ex, ey,
                                        juce::Colours::transparentBlack,
                                        ex + emberR, ey,
                                        true);
            ember.addColour (0.35, juce::Colour (0xFFFF5E2B).withAlpha (emberAlpha * 0.65f));
            g.setGradientFill (ember);
            g.fillEllipse (ex - emberR, ey - emberR, emberR * 2.0f, emberR * 2.0f);
        }

        // Radial vignette feather so the dwarf melts naturally into the dreamcore sky
        const auto hc = drawHero.getCentre();
        const float outerR = drawHero.getWidth() * 0.52f;
        juce::ColourGradient feather (juce::Colours::transparentBlack, hc.x, hc.y,
                                      kBgDeep.withAlpha (0.85f), hc.x + outerR, hc.y,
                                      true);
        feather.addColour (0.64, juce::Colours::transparentBlack);
        feather.addColour (0.88, kBgDeep.withAlpha (0.55f));
        g.setGradientFill (feather);
        g.fillRect (drawHero);
        g.restoreState();

        // Animated lavender/cyan smoke rising from the cone side
        for (const auto& p : smokePuffs)
        {
            const float normLife = juce::jlimit (0.0f, 1.0f, p.life / p.maxLife);
            const float fade = std::sin (normLife * juce::MathConstants<float>::pi);
            const float px = drawHero.getX() + p.x * drawHero.getWidth();
            const float py = drawHero.getY() + p.y * drawHero.getHeight();
            const auto col = p.isCyan ? kCyanGlow : juce::Colour (0xFFD1A3FF);
            juce::ColourGradient puff (col.withAlpha (p.alpha * fade * (0.85f + energy * 0.8f)),
                                       px, py,
                                       col.withAlpha (0.0f),
                                       px + p.radius, py,
                                       true);
            g.setGradientFill (puff);
            g.fillEllipse (px - p.radius, py - p.radius, p.radius * 2.0f, p.radius * 2.0f);
        }

        // Animated floating violet elixir bubbles on the goblet side
        for (const auto& b : elixirBubbles)
        {
            const float normLife = juce::jlimit (0.0f, 1.0f, b.life / b.maxLife);
            const float fade = std::sin (normLife * juce::MathConstants<float>::pi);
            const float bx = drawHero.getX() + b.x * drawHero.getWidth();
            const float by = drawHero.getY() + b.y * drawHero.getHeight();
            g.setColour (juce::Colour (0xFFD88CFF).withAlpha (0.55f * fade));
            g.drawEllipse (bx - b.radius, by - b.radius, b.radius * 2.0f, b.radius * 2.0f, 1.1f);
            g.setColour (juce::Colours::white.withAlpha (0.5f * fade));
            g.fillEllipse (bx - b.radius * 0.4f, by - b.radius * 0.4f, b.radius * 0.35f, b.radius * 0.35f);
        }
    }

    // Header glass bar
    g.setColour (juce::Colour (0xBD120924));
    g.fillRoundedRectangle (headerBounds, 12.0f);
    g.setColour (kPlumBorder.withAlpha (0.5f));
    g.drawRoundedRectangle (headerBounds, 12.0f, 1.0f);

    // Header icon emblem + title
    if (iconImage.isValid())
    {
        const auto iconRect = juce::Rectangle<float> (headerBounds.getX() + 12.0f,
                                                      headerBounds.getY() + 6.0f,
                                                      headerBounds.getHeight() - 12.0f,
                                                      headerBounds.getHeight() - 12.0f);
        g.saveState();
        juce::Path clip;
        clip.addRoundedRectangle (iconRect, 8.0f);
        g.reduceClipRegion (clip);
        g.drawImage (iconImage, iconRect, juce::RectanglePlacement::fillDestination);
        g.restoreState();
        g.setColour (kVioletGlow.withAlpha (0.65f));
        g.drawRoundedRectangle (iconRect, 8.0f, 1.0f);
    }

    const float titleX = headerBounds.getX() + 60.0f;
    g.setColour (kTextBright);
    g.setFont (juce::Font (juce::FontOptions (21.0f).withStyle ("Bold")));
    g.drawText ("NACHTVOX",
                juce::Rectangle<float> (titleX, headerBounds.getY() + 5.0f, 210.0f, 26.0f),
                juce::Justification::centredLeft,
                false);

    g.setColour (kCyanGlow.withAlpha (0.78f));
    g.setFont (juce::Font (juce::FontOptions (9.5f).withStyle ("Bold")));
    g.drawText ("DREAMCORE  VOCAL  ALCHEMY  VST3",
                juce::Rectangle<float> (titleX + 1.0f, headerBounds.getY() + 29.0f, 250.0f, 14.0f),
                juce::Justification::centredLeft,
                false);

    // Side stereo meters
    drawMeterBar (g, inMeterBounds,  dispInL,  dispInR,  "IN",  kCyanGlow, kVioletGlow);
    drawMeterBar (g, outMeterBounds, dispOutL, dispOutR, "OUT", kPinkGlow, kVioletGlow);

    // GR bar + Auto-Duck pill under the wizard dwarf
    {
        g.setColour (juce::Colour (0xAA120922));
        g.fillRoundedRectangle (grBarBounds, 7.0f);
        g.setColour (juce::Colour (0x44B07CFF));
        g.drawRoundedRectangle (grBarBounds, 7.0f, 1.0f);

        const float grNorm = juce::jlimit (0.0f, 1.0f, dispGrDb / 14.0f);
        const auto inner = grBarBounds.reduced (58.0f, 7.0f).withX (grBarBounds.getX() + 44.0f).withWidth (grBarBounds.getWidth() - 96.0f);
        g.setColour (juce::Colour (0x55291A47));
        g.fillRoundedRectangle (inner, 3.0f);
        if (grNorm > 0.01f)
        {
            const auto fill = inner.withWidth (inner.getWidth() * grNorm);
            juce::ColourGradient grad (kVioletGlow, fill.getX(), fill.getY(), kPinkGlow, fill.getRight(), fill.getY(), false);
            g.setGradientFill (grad);
            g.fillRoundedRectangle (fill, 3.0f);
        }

        g.setColour (kTextMuted);
        g.setFont (juce::Font (juce::FontOptions (9.5f).withStyle ("Bold")));
        g.drawText ("GR", grBarBounds.withWidth (40.0f), juce::Justification::centred, false);
        g.setColour (kTextBright);
        g.drawText ("-" + juce::String (dispGrDb, 1) + " dB",
                    grBarBounds.withX (grBarBounds.getRight() - 50.0f).withWidth (46.0f),
                    juce::Justification::centred, false);
    }

    {
        const bool ducking = dispDuck > 0.12f;
        g.setColour (ducking ? juce::Colour (0xCC1E1240) : juce::Colour (0xAA120922));
        g.fillRoundedRectangle (duckPillBounds, 7.0f);
        g.setColour (ducking ? kCyanGlow.withAlpha (0.85f) : juce::Colour (0x44B07CFF));
        g.drawRoundedRectangle (duckPillBounds, 7.0f, 1.0f);

        const float dotX = duckPillBounds.getX() + 12.0f;
        const float dotY = duckPillBounds.getCentreY();
        g.setColour (kCyanGlow.withAlpha (0.3f + dispDuck * 0.7f));
        g.fillEllipse (dotX - 3.5f, dotY - 3.5f, 7.0f, 7.0f);

        g.setColour (ducking ? kCyanGlow : kTextMuted);
        g.setFont (juce::Font (juce::FontOptions (9.5f).withStyle ("Bold")));
        g.drawText (ducking ? "SPACE DUCK" : "SPACE OPEN",
                    duckPillBounds.withTrimmedLeft (16.0f),
                    juce::Justification::centred, false);
    }

    // Bottom frosted control dock
    g.setColour (kPlumGlass);
    g.fillRoundedRectangle (dockBounds, 16.0f);

    // Subtle violet top highlight gradient inside dock
    juce::ColourGradient topSheen (kVioletGlow.withAlpha (0.14f),
                                   dockBounds.getCentreX(), dockBounds.getY(),
                                   juce::Colours::transparentBlack,
                                   dockBounds.getCentreX(), dockBounds.getY() + 65.0f,
                                   false);
    g.setGradientFill (topSheen);
    g.fillRoundedRectangle (dockBounds, 16.0f);

    g.setColour (kPlumBorder);
    g.drawRoundedRectangle (dockBounds, 16.0f, 1.2f);

    // Vertical divider separating main 6 vocal knobs and master section
    const float dividerX = dockBounds.getX() + dockBounds.getWidth() * 0.775f;
    g.setColour (juce::Colour (0x44B07CFF));
    g.drawLine (dividerX, dockBounds.getY() + 20.0f, dividerX, dockBounds.getBottom() - 20.0f, 1.0f);

    // Subtle master section tag
    g.setColour (kTextMuted.withAlpha (0.75f));
    g.setFont (juce::Font (juce::FontOptions (9.0f).withStyle ("Bold")));
    g.drawText ("MASTER",
                juce::Rectangle<float> (dividerX, dockBounds.getY() + 8.0f, dockBounds.getRight() - dividerX, 14.0f),
                juce::Justification::centred, false);

    // Subtle border frame for whole plugin
    g.setColour (juce::Colour (0x33C79BFF));
    g.drawRect (full.reduced (0.5f), 1.0f);
}

void NachtvoxAudioProcessorEditor::resized()
{
    const auto bounds = getLocalBounds().reduced (18, 14).toFloat();

    // Header bar
    headerBounds = bounds.withHeight (50.0f);
    bypassButton.setBounds (static_cast<int> (headerBounds.getRight() - 104.0f),
                            static_cast<int> (headerBounds.getY() + 10.0f),
                            92, 30);
    presetBox.setBounds (static_cast<int> (headerBounds.getRight() - 294.0f),
                         static_cast<int> (headerBounds.getY() + 10.0f),
                         178, 30);

    // Bottom control dock
    const float dockH = 162.0f;
    dockBounds = juce::Rectangle<float> (bounds.getX(), bounds.getBottom() - dockH, bounds.getWidth(), dockH);

    // Middle stage (dwarf + flanking meters)
    const float stageTop = headerBounds.getBottom() + 8.0f;
    const float stageBottom = dockBounds.getY() - 10.0f;
    const float stageH = stageBottom - stageTop;

    const float heroSize = juce::jmin (336.0f, stageH - 22.0f);
    heroBounds = juce::Rectangle<float> (bounds.getCentreX() - heroSize * 0.5f,
                                         stageTop - 4.0f,
                                         heroSize, heroSize);

    // Telemetry bars under hero
    const float stripY = heroBounds.getBottom() + 2.0f;
    grBarBounds = juce::Rectangle<float> (bounds.getCentreX() - 165.0f, stripY, 214.0f, 22.0f);
    duckPillBounds = juce::Rectangle<float> (grBarBounds.getRight() + 8.0f, stripY, 108.0f, 22.0f);

    // Flanking stereo meters
    const float meterW = 48.0f;
    const float meterH = juce::jmin (250.0f, stageH - 40.0f);
    const float meterY = stageTop + (stageH - meterH) * 0.5f;
    inMeterBounds  = juce::Rectangle<float> (bounds.getX() + 12.0f, meterY, meterW, meterH);
    outMeterBounds = juce::Rectangle<float> (bounds.getRight() - 12.0f - meterW, meterY, meterW, meterH);

    // Place 6 main knobs
    const float mainWidth = dockBounds.getWidth() * 0.775f;
    const auto mainArea = dockBounds.withWidth (mainWidth).reduced (16.0f, 18.0f);
    const float cellW = mainArea.getWidth() / 6.0f;

    auto layoutKnob = [] (KnobUnit& unit, juce::Rectangle<float> cell, bool isSmall)
    {
        const float titleH = 18.0f;
        const float valueH = 16.0f;
        const float dialSize = juce::jmin (cell.getWidth() - 10.0f, cell.getHeight() - titleH - valueH - 4.0f);
        const float capped = isSmall ? juce::jmin (dialSize, 74.0f) : juce::jmin (dialSize, 90.0f);

        unit.titleLabel.setBounds (juce::Rectangle<float> (cell.getX(), cell.getY(), cell.getWidth(), titleH).toNearestInt());
        unit.slider.setBounds (juce::Rectangle<float> (cell.getCentreX() - capped * 0.5f,
                                                       cell.getY() + titleH + 2.0f,
                                                       capped, capped).toNearestInt());
        unit.valueLabel.setBounds (juce::Rectangle<float> (cell.getX(),
                                                           cell.getY() + titleH + capped + 2.0f,
                                                           cell.getWidth(), valueH).toNearestInt());
    };

    std::array<KnobUnit*, 6> mainKnobs = { &cleanKnob, &driveKnob, &smashKnob, &airKnob, &doubleKnob, &spaceKnob };
    for (size_t i = 0; i < mainKnobs.size(); ++i)
    {
        const auto cell = juce::Rectangle<float> (mainArea.getX() + static_cast<float> (i) * cellW,
                                                  mainArea.getY(),
                                                  cellW,
                                                  mainArea.getHeight());
        layoutKnob (*mainKnobs[i], cell, false);
    }

    // Place 2 master knobs
    const auto masterArea = dockBounds.withTrimmedLeft (mainWidth).reduced (12.0f, 24.0f);
    const float masterCellW = masterArea.getWidth() * 0.5f;
    layoutKnob (mixKnob,    masterArea.withWidth (masterCellW), true);
    layoutKnob (outputKnob, masterArea.withTrimmedLeft (masterCellW), true);
}

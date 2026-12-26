#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
namespace jl {
const juce::Colour navy(0xff070c18), green(0xff39ff14);
struct Look : juce::LookAndFeel_V4 {
    Look() {
        setColour(juce::ComboBox::backgroundColourId, navy);
        setColour(juce::PopupMenu::backgroundColourId, navy);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(0xff7a1020));
    }
    // Botones invisibles: el arte es la imagen de fondo
    void drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) override {
        if (over || down) { g.setColour(juce::Colours::white.withAlpha(down ? .18f : .08f)); g.fillRoundedRectangle(b.getLocalBounds().toFloat(), 10); }
    }
    juce::Font getComboBoxFont(juce::ComboBox&) override { return juce::Font(juce::FontOptions(28.0f)); }
    juce::Font getPopupMenuFont() override { return juce::Font(juce::FontOptions(18.0f)); }
    void drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override {
        const auto c = juce::Rectangle<int>(x, y, w, h).toFloat().getCentre();
        g.setGradientFill({juce::Colour(0xff4a4d52), c.x - 40, c.y - 40, juce::Colour(0xff0b0c0e), c.x + 40, c.y + 40, false});
        g.fillEllipse(c.x - 54, c.y - 54, 108, 108);
        juce::Path p; p.addRoundedRectangle(-4, -54, 8, 34, 3);
        g.setColour(juce::Colours::white);
        g.fillPath(p, juce::AffineTransform::rotation(a0 + pos * (a1 - a0)).translated(c.x, c.y));
    }
    void drawLinearSlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle, juce::Slider&) override {
        const float cy = y + h * .5f;
        g.fillAll(navy);
        g.setColour(juce::Colour(0xff1c2a3a)); g.fillRoundedRectangle((float) x, cy - 9, (float) w, 18, 4);
        g.setColour(green); g.fillRoundedRectangle((float) x, cy - 8, pos - x, 16, 4);
        g.setGradientFill({juce::Colours::white, pos - 16, cy, juce::Colours::darkgrey, pos + 16, cy, false});
        g.fillRoundedRectangle(pos - 16, cy - 24, 32, 48, 5);
    }
};
}

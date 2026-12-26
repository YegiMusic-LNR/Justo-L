#pragma once
#include "PluginProcessor.h"
#include "GUI/Look.h"

// Todo se dibuja en coordenadas de la imagen (1536x1024) y se escala
class Panel : public juce::Component, private juce::Timer {
public:
    explicit Panel(JustoProcessor&);
    ~Panel() override { setLookAndFeel(nullptr); }
    void paint(juce::Graphics&) override;
private:
    void timerCallback() override;
    void refreshPresets();
    void choosePreset(int id);
    void savePreset(bool rename);
    void menu();
    JustoProcessor& p;
    jl::Look look;
    juce::Image bg;
    juce::Slider refS, tgtS, offS, rngS, adv[3];
    juce::TextButton power, save, load, del, gear, info, ledRef, ledTgt, modes[3], quals[3];
    juce::ComboBox presets;
    juce::OwnedArray<juce::AudioProcessorValueTreeState::SliderAttachment> att;
    std::unique_ptr<juce::FileChooser> chooser;
    float shown[4] {};
};

class JustoEditor : public juce::AudioProcessorEditor {
public:
    explicit JustoEditor(JustoProcessor& p) : AudioProcessorEditor(p), panel(p) {
        addAndMakeVisible(panel);
        panel.setTransform(juce::AffineTransform::scale(0.6f));
        setSize(922, 614);
    }
private:
    Panel panel;
};

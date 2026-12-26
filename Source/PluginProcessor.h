#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "DSP/Align.h"
#include "Presets/Presets.h"

class JustoProcessor : public juce::AudioProcessor, private juce::Thread, private juce::Timer {
public:
    static constexpr int points = 400;
    JustoProcessor();
    ~JustoProcessor() override;
    void prepareToPlay(double, int) override;
    void releaseResources() override { stopThread(2000); }
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Justo-L"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.2; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    float get(const char* id) const { return apvts.getRawParameterValue(id)->load(); }
    void set(const char* id, float v);
    juce::ValueTree copyState();
    void restore(juce::ValueTree);
    void applyFactory(int);

    juce::AudioProcessorValueTreeState apvts;
    juce::String presetName { "Voces Perfectas" };
    std::atomic<int> autoDelay { 0 }, latency { 0 };
    std::atomic<float> meter[4] {}, waveRef[points] {}, waveOut[points] {};
    std::atomic<int> wavePos { 0 };
private:
    void run() override;
    void timerCallback() override;
    int rangeSamples() const;
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    jl::Delay refDelay[2], tgtDelay[2];
    std::vector<float> capR, capT;
    int capPos = 0, waveCount = 0;
    float peakR = 0, peakO = 0;
    std::atomic<bool> capFull { false };
    double sr = 44100;
};

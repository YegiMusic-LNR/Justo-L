#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace juce;

AudioProcessorValueTreeState::ParameterLayout JustoProcessor::layout() {
    AudioProcessorValueTreeState::ParameterLayout l;
    auto f = [&](const char* id, const char* n, float a, float b, float step, float def) {
        l.add(std::make_unique<AudioParameterFloat>(ParameterID{id, 1}, n, NormalisableRange<float>(a, b, step), def)); };
    auto b = [&](const char* id, const char* n, bool def) {
        l.add(std::make_unique<AudioParameterBool>(ParameterID{id, 1}, n, def)); };
    b("on", "Encendido", true);  b("listen", "Escuchar principal", false);
    b("mute", "Silenciar desfasada", false);  b("lowlat", "Baja latencia", false);
    f("refgain", "Voz Principal dB", -48, 12, .1f, 0);  f("tgtgain", "Voz Desfasada dB", -48, 12, .1f, 0);
    f("offset", "Desfase ms", -100, 100, .001f, 0);     f("range", "Rango %", 0, 100, 1, 50);
    f("sens", "Sensibilidad %", 0, 100, 1, 50);         f("window", "Ventana ms", 250, 1000, 10, 500);
    f("conf", "Confianza", .1f, .9f, .01f, .4f);
    l.add(std::make_unique<AudioParameterChoice>(ParameterID{"mode", 1}, "Modo", StringArray{"Automático", "Manual", "Avanzado"}, 0));
    l.add(std::make_unique<AudioParameterChoice>(ParameterID{"quality", 1}, "Calidad", StringArray{"Natural", "Pro", "Ultra"}, 0));
    return l;
}

JustoProcessor::JustoProcessor()
    : AudioProcessor(BusesProperties().withInput("Voz Desfasada", AudioChannelSet::stereo(), true)
                                      .withInput("Voz Principal", AudioChannelSet::stereo(), true)
                                      .withOutput("Salida", AudioChannelSet::stereo(), true)),
      Thread("Justo-L analisis"), apvts(*this, nullptr, "JUSTOL", layout()) {
    // Instancia nueva: recupera el ultimo preset usado
    if (auto x = parseXML(jl::userDir().getSiblingFile("last.xml"))) restore(ValueTree::fromXml(*x));
    startTimerHz(10);
}
JustoProcessor::~JustoProcessor() {
    stopTimer(); stopThread(2000);
    if (auto x = copyState().createXml()) x->writeTo(jl::userDir().getSiblingFile("last.xml"));
}

bool JustoProcessor::isBusesLayoutSupported(const BusesLayout& b) const {
    const auto in = b.getMainInputChannelSet(), side = b.getChannelSet(true, 1);
    auto ok = [](const AudioChannelSet& s) { return s == AudioChannelSet::mono() || s == AudioChannelSet::stereo(); };
    return ok(in) && in == b.getMainOutputChannelSet() && (side.isDisabled() || ok(side));
}

int JustoProcessor::rangeSamples() const { return roundToInt(jmax(1.0f, get("range")) * 0.001 * sr); }

void JustoProcessor::prepareToPlay(double rate, int) {
    stopThread(2000);
    sr = rate;
    const int maxL = roundToInt(0.1 * sr);
    for (int c = 0; c < 2; ++c) { refDelay[c].prepare(2 * maxL, int(sr * .02)); tgtDelay[c].prepare(2 * maxL, int(sr * .02)); }
    capR.assign((size_t) sr, 0.0f); capT.assign((size_t) sr, 0.0f);
    capPos = 0; capFull = false;
    timerCallback();
    startThread(Thread::Priority::low);
}

void JustoProcessor::timerCallback() {
    const int L = get("lowlat") > .5f ? 0 : rangeSamples();
    latency = L;
    if (L != getLatencySamples()) setLatencySamples(L);
}

void JustoProcessor::processBlock(AudioBuffer<float>& buffer, MidiBuffer&) {
    ScopedNoDenormals noDenormals;
    auto main = getBusBuffer(buffer, true, 0);
    auto side = getBusBuffer(buffer, true, 1);
    const int ch = jmin(2, main.getNumChannels()), sc = side.getNumChannels();
    const int L = latency.load(), D = rangeSamples(), mode = (int) get("mode");
    const bool on = get("on") > .5f, listen = get("listen") > .5f, mute = get("mute") > .5f;
    const float gr = Decibels::decibelsToGain(get("refgain")), gt = Decibels::decibelsToGain(get("tgtgain"));
    const int wanted = mode == 1 ? roundToInt(get("offset") * 0.001 * sr) : autoDelay.load();
    const int delay = jlimit(L > 0 ? -jmin(D, L) : 0, D, wanted);
    const int capLen = jmin((int) capR.size(), roundToInt((mode == 2 ? get("window") : 500.0f) * 0.001 * sr));
    float pk[4] {};

    for (int i = 0; i < buffer.getNumSamples(); ++i) {
        float ref[2] {}, in[2] {};
        for (int c = 0; c < ch; ++c) {
            in[c] = main.getSample(c, i);
            ref[c] = sc > 0 ? side.getSample(jmin(c, sc - 1), i) : 0.0f;
        }
        if (mode != 1 && sc > 0 && ! capFull.load(std::memory_order_acquire)) {
            capR[(size_t) capPos] = ref[0] + (ch > 1 ? ref[1] : 0.0f);
            capT[(size_t) capPos] = in[0] + (ch > 1 ? in[1] : 0.0f);
            if (++capPos >= capLen) capFull.store(true, std::memory_order_release);
        }
        for (int c = 0; c < ch; ++c) {
            const float r = refDelay[c].process(ref[c], L);
            const float t = tgtDelay[c].process(in[c], on ? L + delay : L);
            float out = t;
            if (on) out = (mute ? 0.0f : t * gt) + (listen ? r * gr : 0.0f);
            main.setSample(c, i, out);
            pk[c] = jmax(pk[c], std::abs(in[c])); pk[2 + c] = jmax(pk[2 + c], std::abs(out));
            if (c == 0) { peakR = jmax(peakR, std::abs(r)); peakO = jmax(peakO, std::abs(out)); }
        }
        if (++waveCount >= int(sr / 200)) {
            const int p = wavePos.load();
            waveRef[p] = peakR; waveOut[p] = peakO; wavePos = (p + 1) % points;
            waveCount = 0; peakR = peakO = 0;
        }
    }
    for (int k = 0; k < 4; ++k) meter[k] = pk[ch == 1 ? (k / 2) * 2 : k];
}

void JustoProcessor::run() {
    while (! threadShouldExit()) {
        wait(100);
        if (! capFull.load(std::memory_order_acquire)) continue;
        const int mode = (int) get("mode"), q = (int) get("quality");
        const int D = rangeSamples();
        const int step = jmax(1, int(sr / (q == 0 ? 8000 : q == 1 ? 12000 : 16000)));
        const float sens = mode == 2 ? get("sens") : 50.0f;
        const auto res = jl::findDelay(capR.data(), capT.data(), capPos, D, step,
                                       -30.0f - 0.4f * sens, mode == 2 ? get("conf") : 0.4f);
        if (res.valid && std::abs(res.delay - autoDelay.load()) > 2) autoDelay = res.delay;
        capPos = 0;
        capFull.store(false, std::memory_order_release);
    }
}

void JustoProcessor::set(const char* id, float v) {
    auto* p = apvts.getParameter(id);
    p->beginChangeGesture(); p->setValueNotifyingHost(p->convertTo0to1(v)); p->endChangeGesture();
}
ValueTree JustoProcessor::copyState() {
    auto s = apvts.copyState();
    s.setProperty("preset", presetName, nullptr);
    s.setProperty("autoMs", autoDelay.load() * 1000.0 / sr, nullptr);
    return s;
}
void JustoProcessor::restore(ValueTree s) {
    if (! s.hasType(apvts.state.getType())) return;
    presetName = s.getProperty("preset", presetName).toString();
    autoDelay = roundToInt((double) s.getProperty("autoMs", 0.0) * 0.001 * sr);
    apvts.replaceState(s);
}
void JustoProcessor::applyFactory(int i) {
    const auto& f = jl::factory[i];
    set("range", f.range); set("sens", f.sens); set("window", f.window); set("conf", f.conf);
    set("mode", (float) f.mode); set("quality", (float) f.quality); set("offset", 0);
    presetName = String::fromUTF8(f.name);
}
void JustoProcessor::getStateInformation(MemoryBlock& m) { if (auto x = copyState().createXml()) copyXmlToBinary(*x, m); }
void JustoProcessor::setStateInformation(const void* d, int n) { if (auto x = getXmlFromBinary(d, n)) restore(ValueTree::fromXml(*x)); }
AudioProcessorEditor* JustoProcessor::createEditor() { return new JustoEditor(*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new JustoProcessor(); }

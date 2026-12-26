#include "PluginEditor.h"
#include <BinaryData.h>
using namespace juce;
static String u(const char* s) { return String::fromUTF8(s); }

Panel::Panel(JustoProcessor& pr) : p(pr) {
    bg = ImageCache::getFromMemory(BinaryData::ui_png, BinaryData::ui_pngSize);
    setLookAndFeel(&look);
    auto slider = [this](Slider& s, const char* id, Rectangle<int> r, bool rotary) {
        s.setSliderStyle(rotary ? Slider::RotaryHorizontalVerticalDrag : Slider::LinearHorizontal);
        s.setTextBoxStyle(Slider::NoTextBox, true, 0, 0);
        if (rotary) s.setRotaryParameters(MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
        s.setBounds(r); addAndMakeVisible(s);
        att.add(new AudioProcessorValueTreeState::SliderAttachment(p.apvts, id, s));
    };
    slider(refS, "refgain", {80, 330, 442, 56}, false);
    slider(tgtS, "tgtgain", {920, 332, 390, 56}, false);
    slider(offS, "offset", {237, 468, 170, 170}, true);
    slider(rngS, "range", {977, 468, 170, 170}, true);
    const char* ids[] = {"sens", "window", "conf"};
    for (int i = 0; i < 3; ++i) {
        slider(adv[i], ids[i], {500, 450 + i * 80, 380, 30}, false);
        adv[i].setSliderStyle(Slider::LinearBar);
        adv[i].setColour(Slider::trackColourId, Colour(0xff1f7a12));
        adv[i].setTextBoxStyle(Slider::TextBoxLeft, true, 380, 30);
    }
    auto button = [this](Button& b, Rectangle<int> r, std::function<void()> fn) {
        b.setBounds(r); b.onClick = std::move(fn); addAndMakeVisible(b); };
    auto flip = [this](const char* id) { p.set(id, p.get(id) > .5f ? 0.0f : 1.0f); };
    button(power, {70, 24, 78, 68}, [flip] { flip("on"); });
    button(ledRef, {196, 281, 44, 44}, [flip] { flip("listen"); });
    button(ledTgt, {992, 281, 44, 44}, [flip] { flip("mute"); });
    for (int i = 0; i < 3; ++i) {
        button(modes[i], {1288, 496 + i * 51, 196, 46}, [this, i] {
            // al pasar a Manual se conserva el desfase detectado
            if (i == 1 && (int) p.get("mode") != 1) p.set("offset", float(p.autoDelay * 1000.0 / p.getSampleRate()));
            p.set("mode", (float) i); });
        button(quals[i], {72, 751 + i * 46, 170, 44}, [this, i] { p.set("quality", (float) i); });
    }
    const SafePointer<Panel> safe(this); // MSVC: no crearlo dentro de la lambda anidada
    button(save, {840, 24, 76, 62}, [this] { savePreset(false); });
    button(load, {950, 24, 76, 62}, [this, safe] {
        chooser = std::make_unique<FileChooser>("Cargar preset", jl::userDir(), "*.justol");
        chooser->launchAsync(FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
            [safe](const FileChooser& c) {
                if (safe == nullptr) return;
                if (auto x = parseXML(c.getResult())) {
                    safe->p.restore(ValueTree::fromXml(*x));
                    safe->p.presetName = c.getResult().getFileNameWithoutExtension();
                    safe->refreshPresets();
                } });
    });
    button(del, {1062, 24, 76, 62}, [this, safe] {
        auto f = jl::userDir().getChildFile(p.presetName + ".justol");
        if (! f.existsAsFile()) return; // los de fabrica estan protegidos
        AlertWindow::showOkCancelBox(MessageBoxIconType::WarningIcon, "Eliminar preset", p.presetName, "Eliminar", "Cancelar", this,
            ModalCallbackFunction::create([safe, f](int ok) {
                if (ok == 0 || safe == nullptr) return;
                f.deleteFile(); safe->p.applyFactory(0); safe->refreshPresets(); }));
    });
    button(gear, {1372, 28, 54, 54}, [this] { menu(); });
    button(info, {1456, 28, 54, 54}, [this] {
        AlertWindow::showMessageBoxAsync(MessageBoxIconType::InfoIcon, "Justo-L 1.0 - YEGI Music",
            u("Entrada principal: Voz Desfasada. Sidechain: Voz Principal.\nLED Principal: escuchar la referencia. LED Desfasada: silenciar."), "OK", this); });
    presets.setBounds(368, 24, 432, 60);
    presets.onChange = [this] { choosePreset(presets.getSelectedId()); };
    addAndMakeVisible(presets);
    refreshPresets();
    setSize(1536, 1024);
    startTimerHz(30);
}

void Panel::refreshPresets() {
    presets.clear(dontSendNotification);
    int id = 1;
    for (auto& f : jl::factory) presets.addItem(u(f.name), id++);
    presets.addSeparator();
    id = 100;
    for (auto& f : jl::userDir().findChildFiles(File::findFiles, false, "*.justol"))
        presets.addItem(f.getFileNameWithoutExtension(), id++);
    presets.setText(p.presetName, dontSendNotification);
}

void Panel::choosePreset(int id) {
    if (id <= 0) return;
    if (id < 100) { p.applyFactory(id - 1); return; }
    const auto name = presets.getText();
    if (auto x = parseXML(jl::userDir().getChildFile(name + ".justol"))) {
        p.restore(ValueTree::fromXml(*x)); p.presetName = name;
    }
}

void Panel::savePreset(bool rename) {
    const auto old = jl::userDir().getChildFile(p.presetName + ".justol");
    if (rename && ! old.existsAsFile()) return;
    auto* w = new AlertWindow(rename ? "Renombrar preset" : "Guardar preset", {}, MessageBoxIconType::NoIcon, this);
    w->addTextEditor("n", p.presetName);
    w->addButton("Aceptar", 1, KeyPress(KeyPress::returnKey));
    w->addButton("Cancelar", 0, KeyPress(KeyPress::escapeKey));
    w->enterModalState(true, ModalCallbackFunction::create(
        [safe = SafePointer<Panel>(this), w, old, rename](int ok) {
            if (ok == 0 || safe == nullptr) return;
            const auto name = File::createLegalFileName(w->getTextEditorContents("n").trim());
            if (name.isEmpty()) return;
            for (auto& f : jl::factory) if (name.equalsIgnoreCase(u(f.name))) return;
            const auto dest = jl::userDir().getChildFile(name + ".justol");
            if (rename && dest.existsAsFile()) return;
            safe->p.presetName = name;
            if (rename) old.moveFileTo(dest);
            else if (auto x = safe->p.copyState().createXml()) x->writeTo(dest);
            safe->refreshPresets();
        }), true);
}

void Panel::menu() {
    PopupMenu m;
    m.addItem(u("Baja latencia (monitoreo)"), true, p.get("lowlat") > .5f, [this] { p.set("lowlat", p.get("lowlat") > .5f ? 0.0f : 1.0f); });
    m.addItem("Renombrar preset actual", [this] { savePreset(true); });
    m.showMenuAsync(PopupMenu::Options().withTargetComponent(gear));
}

void Panel::timerCallback() {
    for (int i = 0; i < 4; ++i) shown[i] = jmax(p.meter[i].load(), shown[i] * 0.85f);
    const int mode = (int) p.get("mode");
    for (auto& a : adv) a.setVisible(mode == 2);
    offS.setEnabled(mode == 1);
    if (presets.getText() != p.presetName) refreshPresets();
    repaint();
}

void Panel::paint(Graphics& g) {
    g.drawImage(bg, Rectangle<float>(0, 0, 1536, 1024));
    auto text = [&g](const String& s, Rectangle<int> r, Colour c, float size) {
        g.setColour(c); g.setFont(Font(FontOptions(size, Font::bold))); g.drawText(s, r, Justification::centred); };
    auto box = [&](const String& s, Rectangle<int> r, Colour c, float size) {
        g.setColour(jl::navy); g.fillRoundedRectangle(r.toFloat(), 8); text(s, r, c, size); };
    auto led = [&g](float x, float y, bool lit) {
        g.setColour(lit ? jl::green.withAlpha(.35f) : Colour(0xff1a1d22)); g.fillEllipse(x - 18, y - 18, 36, 36);
        g.setColour(lit ? jl::green : Colour(0xff6a7078)); g.fillEllipse(x - 13, y - 13, 26, 26); };

    const bool on = p.get("on") > .5f;
    if (! on) { g.setColour(Colours::black.withAlpha(.65f)); g.fillRoundedRectangle(70, 24, 78, 68, 10); }
    led(218, 303, p.get("listen") > .5f);
    led(1014, 303, p.get("mute") < .5f);
    for (int i = 0; i < 3; ++i) {
        led(1310, 519.0f + i * 51, (int) p.get("mode") == i);
        led(92, 773.0f + i * 46, (int) p.get("quality") == i);
    }
    const int xs[] = {72, 105, 1413, 1446};
    for (int m = 0; m < 4; ++m) {
        const float lvl = jlimit(0.0f, 1.0f, (Decibels::gainToDecibels(shown[m]) + 48.0f) / 48.0f);
        for (int s = 0; s < 10; ++s) {
            g.setColour(s < roundToInt(lvl * 10) ? jl::green : Colour(0xff0f2a14));
            g.fillRect(xs[m], 255 - s * 12, 22, 9);
        }
    }
    box(String(p.get("refgain"), 1) + " dB", {530, 338, 118, 36}, Colours::white, 28);
    box(String(p.get("tgtgain"), 1) + " dB", {1318, 340, 120, 36}, Colours::white, 28);
    const double sr = p.getSampleRate() > 0 ? p.getSampleRate() : 44100.0;
    const double ms = (int) p.get("mode") == 1 ? p.get("offset") : p.autoDelay * 1000.0 / sr;
    box(String(ms, 2) + " ms", {242, 632, 162, 40}, jl::green, 30);
    box(String((int) p.get("range")) + " %", {985, 632, 160, 40}, jl::green, 30);
    box(String(p.latency * 1000.0 / sr, 1) + " ms", {1294, 780, 182, 74}, jl::green, 40);
    if ((int) p.get("mode") == 2) {
        const char* names[] = {"Sensibilidad (%)", "Ventana (ms)", "Confianza"};
        for (int i = 0; i < 3; ++i) text(names[i], {500, 422 + i * 80, 380, 26}, Colours::white, 22);
    }
    // Visualizador: rojo = principal, verde = salida
    const Rectangle<int> w(292, 702, 950, 192);
    g.setColour(jl::navy); g.fillRect(w);
    const int start = p.wavePos.load();
    for (int i = 0; i < JustoProcessor::points; ++i) {
        const int k = (start + i) % JustoProcessor::points;
        const float x = w.getX() + i * (w.getWidth() / (float) JustoProcessor::points), cy = (float) w.getCentreY();
        const float r = jmin(1.0f, p.waveRef[k].load()) * 94, o = jmin(1.0f, p.waveOut[k].load()) * 94;
        g.setColour(Colour(0xffd0182c)); g.fillRect(x, cy - r, 2.0f, 2 * r + 1);
        g.setColour(jl::green.withAlpha(.8f)); g.fillRect(x, cy - o, 1.5f, 2 * o + 1);
    }
}

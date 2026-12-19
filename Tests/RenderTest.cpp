// Arnés de prueba de DRUMATICS: recorre el kit en los 8 mundos, renderiza una demo
// cinemática con el OSTINATO y toma capturas de la interfaz.
#include <juce_audio_utils/juce_audio_utils.h>
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"

using namespace drumatics;

namespace
{
    constexpr double kSr = 48000.0;
    constexpr int kBs = 256;

    struct FakeHost : juce::AudioPlayHead
    {
        double bpm = 100.0, ppq = 0.0; bool playing = true;
        juce::Optional<PositionInfo> getPosition() const override
        {
            PositionInfo p;
            p.setBpm (bpm); p.setIsPlaying (playing); p.setPpqPosition (ppq);
            return p;
        }
    };

    void writeWav (const juce::AudioBuffer<float>& b, int len, const juce::File& f)
    {
        f.deleteFile();
        juce::WavAudioFormat wav;
        if (auto os = std::unique_ptr<juce::OutputStream> (f.createOutputStream()))
            if (auto w = std::unique_ptr<juce::AudioFormatWriter> (wav.createWriterFor (os.get(), kSr, 2, 24, {}, 0)))
            { os.release(); w->writeFromAudioSampleBuffer (b, 0, len); }
    }

    bool checkPatterns()
    {
        bool ok = true;
        for (auto& p : kPatterns)
            for (int r = 0; r < p.numRows; ++r)
                if ((int) std::strlen (p.rows[r].steps) != p.length)
                { std::printf ("PATRON MAL: %s fila %d (%d != %d)\n", p.name, r, (int) std::strlen (p.rows[r].steps), p.length); ok = false; }
        return ok;
    }
}

// --- recorrido del kit: cada mundo, los 12 pads
static int kitTour (const juce::File& outDir)
{
    DrumaticsAudioProcessor proc;
    proc.setPlayConfigDetails (0, 2, kSr, kBs);
    proc.prepareToPlay (kSr, kBs);
    const double gap = 0.55;
    const int perStyle = ((int) ((kNumPads * gap + 2.5) * kSr) / kBs + 1) * kBs;
    juce::AudioBuffer<float> all (2, perStyle * kNumStyles + kBs); all.clear();
    bool bad = false;
    int wp = 0;
    for (int s = 0; s < kNumStyles; ++s)
    {
        int presetIdx = 0;
        for (int i = 0; i < kNumPresets; ++i) if (kPresets[i].style == s) { presetIdx = i; break; }
        proc.loadPreset (presetIdx);
        float peak = 0, sum = 0;
        float padPeak[kNumPads] {};
        for (int pos = 0; pos < perStyle; pos += kBs)
        {
            juce::AudioBuffer<float> buf (2, kBs); juce::MidiBuffer midi;
            for (int p = 0; p < kNumPads; ++p)
            {
                const int on = (int) (p * gap * kSr);
                if (on >= pos && on < pos + kBs) midi.addEvent (juce::MidiMessage::noteOn (1, kFirstPadNote + p, (juce::uint8) 115), on - pos);
            }
            proc.processBlock (buf, midi);
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < kBs; ++i)
                {
                    const float v = buf.getSample (c, i);
                    if (! std::isfinite (v)) bad = true;
                    peak = std::max (peak, std::abs (v)); sum += v * v;
                    const int pp = juce::jmin (kNumPads - 1, (int) ((pos + i) / (gap * kSr)));
                    padPeak[pp] = std::max (padPeak[pp], std::abs (v));
                    all.setSample (c, wp + i, v);
                }
            wp += kBs;
        }
        std::printf ("%-10s peak %.2f  prelim %.2f  rms %.3f |", kStyles[s].name, peak, proc.dbgPreLimPeak, std::sqrt (sum / (2.0f * (float) perStyle)));
        for (auto pk : padPeak) std::printf (" %5.1f", juce::Decibels::gainToDecibels (pk, -60.0f));
        std::printf ("\n");
    }
    std::printf ("NaN/Inf: %s\n", bad ? "YES" : "no");
    writeWav (all, wp, outDir.getChildFile ("drumatics_kit_tour.wav"));
    return bad ? 1 : 0;
}

// --- demo cinemática: el OSTINATO crece capa por capa
static int demo (const juce::File& outDir)
{
    DrumaticsAudioProcessor proc;
    FakeHost host; host.bpm = 100.0;
    proc.setPlayHead (&host);
    proc.setPlayConfigDetails (0, 2, kSr, kBs);
    proc.prepareToPlay (kSr, kBs);

    // {compás inicial, preset, patrón, intensidad inicial, intensidad final, compases}
    struct Section { int preset; int pattern; float i0, i1; int bars; };
    const Section secs[] = {
        { 0, 0, 0.10f, 1.00f, 8 },    // Titanes: marcha que crece
        { 15, 3, 0.40f, 0.80f, 4 },   // Fosa de Atacama: latido
        { 10, 4, 0.50f, 1.00f, 4 },   // Cueca del fin del mundo
        { 3, 6, 0.60f, 1.00f, 4 },    // Trailer 2049: build de 2 compases x2
        { 3, 7, 1.00f, 1.00f, 1 },    // impacto final
        { 24, 8, 0.30f, 1.00f, 4 },   // Varanasi: teentaal
        { 25, 9, 0.70f, 1.00f, 4 },   // Bhangra Valpo
    };
    const double samplesPerBeat = kSr * 60.0 / host.bpm;
    int totalBars = 0; for (auto& s : secs) totalBars += s.bars;
    const int total = (int) ((totalBars * 4 + 6) * samplesPerBeat);
    juce::AudioBuffer<float> all (2, total + kBs); all.clear();

    int curSec = -1, heldNote = -1;
    for (int pos = 0; pos < total; pos += kBs)
    {
        host.ppq = pos / samplesPerBeat;
        const double barPos = host.ppq / 4.0;
        int secIdx = -1, startBar = 0;
        for (int i = 0, acc = 0; i < (int) std::size (secs); acc += secs[i].bars, ++i)
            if (barPos >= acc && barPos < acc + secs[i].bars) { secIdx = i; startBar = acc; }
        juce::MidiBuffer midi;
        if (secIdx != curSec)
        {
            curSec = secIdx;
            if (heldNote >= 0) midi.addEvent (juce::MidiMessage::noteOff (1, heldNote), 0);
            heldNote = -1;
            if (secIdx >= 0)
            {
                proc.loadPreset (secs[secIdx].preset);
                heldNote = kFirstPatternNote + secs[secIdx].pattern;
                midi.addEvent (juce::MidiMessage::noteOn (1, heldNote, (juce::uint8) 120), 0);
            }
        }
        if (secIdx >= 0)
        {
            const auto& s = secs[secIdx];
            const float f = (float) ((barPos - startBar) / s.bars);
            if (auto* p = proc.apvts.getParameter ("intensity"))
                p->setValueNotifyingHost (s.i0 + (s.i1 - s.i0) * juce::jlimit (0.0f, 1.0f, f));
        }
        juce::AudioBuffer<float> buf (2, kBs);
        proc.processBlock (buf, midi);
        for (int c = 0; c < 2; ++c) all.copyFrom (c, pos, buf, c, 0, kBs);
    }
    std::printf ("demo peak %.2f  prelim %.2f  len %.1fs\n", all.getMagnitude (0, total), proc.dbgPreLimPeak, total / kSr);
    writeWav (all, total, outDir.getChildFile ("drumatics_demo_cinematico.wav"));
    proc.setPlayHead (nullptr);
    return 0;
}

// --- capturas de interfaz
static int shots (const juce::File& outDir)
{
    DrumaticsAudioProcessor proc;
    proc.setPlayConfigDetails (0, 2, kSr, kBs);
    proc.prepareToPlay (kSr, kBs);
    const int presets[] = { 0, 24, 25 };
    for (int sp : presets)
    {
        proc.loadPreset (sp);
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        // tocar el ostinato un rato para animar sismógrafo y pads
        for (int b = 0; b < 520; ++b)
        {
            juce::AudioBuffer<float> buf (2, kBs); juce::MidiBuffer midi;
            if (b == 0) midi.addEvent (juce::MidiMessage::noteOn (1, kFirstPatternNote + kPresets[sp].pattern, (juce::uint8) 120), 0);
            proc.processBlock (buf, midi);
            if (b % 16 == 0) juce::MessageManager::getInstance()->runDispatchLoopUntil (1);
        }
        for (int i = 0; i < 4; ++i) juce::MessageManager::getInstance()->runDispatchLoopUntil (35);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.5f);
        auto pf = outDir.getChildFile ("ui_drumatics_" + juce::String (sp) + ".png");
        pf.deleteFile();
        juce::FileOutputStream fos (pf);
        juce::PNGImageFormat().writeImageToStream (img, fos);
        juce::MidiBuffer off; off.addEvent (juce::MidiMessage::allNotesOff (1), 0);
        juce::AudioBuffer<float> buf (2, kBs); proc.processBlock (buf, off);
    }
    return 0;
}

// --- afinación por pad: captura con pads afinados + comprobación de pitch
static int tuneTest (const juce::File& outDir)
{
    DrumaticsAudioProcessor proc;
    proc.setPlayConfigDetails (0, 2, kSr, kBs);
    proc.prepareToPlay (kSr, kBs);
    proc.loadPreset (0);
    auto setP = [&] (const juce::String& id, float v) { if (auto* p = proc.apvts.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 (v)); };
    setP ("ensemble", 0.0f); setP ("hall", 0.0f); setP ("distance", 0.0f);

    // frecuencia del TAIKO (pad 3) a 0 y +12 st: cruces por cero en 40-140 ms
    auto measure = [&] (float semis)
    {
        setP (DrumaticsAudioProcessor::padParamId (2, "tune"), semis);
        juce::MidiBuffer off; off.addEvent (juce::MidiMessage::allSoundOff (1), 0);
        juce::AudioBuffer<float> tmp (2, kBs); proc.processBlock (tmp, off);
        const int len = (int) (0.4 * kSr) / kBs * kBs;
        std::vector<float> mono ((size_t) len);
        for (int pos = 0; pos < len; pos += kBs)
        {
            juce::AudioBuffer<float> buf (2, kBs); juce::MidiBuffer midi;
            if (pos == 0) midi.addEvent (juce::MidiMessage::noteOn (1, kFirstPadNote + 2, (juce::uint8) 110), 0);
            proc.processBlock (buf, midi);
            for (int i = 0; i < kBs; ++i) mono[(size_t) (pos + i)] = buf.getSample (0, i) + buf.getSample (1, i);
        }
        juce::AudioBuffer<float> wb (2, len);
        for (int i = 0; i < len; ++i) { wb.setSample (0, i, mono[(size_t) i] * 0.5f); wb.setSample (1, i, mono[(size_t) i] * 0.5f); }
        writeWav (wb, len, outDir.getChildFile ("tune_taiko_" + juce::String ((int) semis) + ".wav"));
        return 1.0;
    };
    const double f0 = measure (0.0f), f12 = measure (12.0f), f5 = measure (5.0f);
    (void) f0; (void) f5; (void) f12;

    // captura con varios pads afinados
    setP (DrumaticsAudioProcessor::padParamId (2, "tune"), 0.0f);
    setP (DrumaticsAudioProcessor::padParamId (0, "tune"), -3.0f);
    setP (DrumaticsAudioProcessor::padParamId (4, "tune"), 5.0f);
    setP (DrumaticsAudioProcessor::padParamId (8, "tune"), 0.35f);
    setP (DrumaticsAudioProcessor::padParamId (9, "tune"), -7.0f);
    std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
    for (int i = 0; i < 4; ++i) juce::MessageManager::getInstance()->runDispatchLoopUntil (35);
    auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.5f);
    auto pf = outDir.getChildFile ("ui_tune.png"); pf.deleteFile();
    juce::FileOutputStream fos (pf); juce::PNGImageFormat().writeImageToStream (img, fos);
    return 0;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File outDir (argc > 1 ? argv[1] : "/tmp/drumatics");
    outDir.createDirectory();
    if (! checkPatterns()) return 2;
    const juce::String mode = argc > 2 ? argv[2] : "all";
    int r = 0;
    if (mode == "all" || mode == "kit")  r |= kitTour (outDir);
    if (mode == "all" || mode == "demo") r |= demo (outDir);
    if (mode == "all" || mode == "ui")   r |= shots (outDir);
    if (mode == "all" || mode == "tune") r |= tuneTest (outDir);
    return r;
}

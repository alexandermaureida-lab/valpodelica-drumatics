#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace drumatics;

namespace
{
    constexpr float kHeadroom = 0.5f;   // -6 dB tras la saturación: aire antes del limitador

    juce::String pct (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + "%"; }

    std::unique_ptr<juce::AudioParameterFloat> unitParam (const juce::String& id, const juce::String& name, float def,
                                                          std::function<juce::String (float, int)> fmt = pct)
    {
        return std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, name, juce::NormalisableRange<float> (0.0f, 1.0f), def,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (std::move (fmt)));
    }

    float padDecayMul (float v) { return std::exp2 ((v - 0.5f) * 4.0f); }   // x0.25 … x4
}

// ============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout DrumaticsAudioProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    juce::StringArray styles;
    for (auto& s : kStyles) styles.add (s.name);
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "style", 1 }, "World", styles, 0));

    // CORE
    layout.add (unitParam ("size",     "Size",     0.60f));
    layout.add (unitParam ("power",    "Power",    0.55f));
    layout.add (unitParam ("ensemble", "Ensemble", 0.50f, [] (float v, int)
    { return "x" + juce::String (1 + (int) std::lround (v * 7.0f)); }));
    layout.add (unitParam ("distance", "Distance", 0.30f));
    layout.add (unitParam ("tension",  "Tension",  0.40f));
    layout.add (unitParam ("tone",     "Tone",     0.60f));

    // CHARACTER
    layout.add (unitParam ("grit",  "Grit",  0.05f));
    layout.add (unitParam ("sub",   "Sub",   0.35f));
    layout.add (unitParam ("tail",  "Tail",  0.50f));
    layout.add (unitParam ("width", "Width", 0.60f));

    // FX
    layout.add (unitParam ("hall", "Hall", 0.50f));
    layout.add (unitParam ("glue", "Glue", 0.45f));

    // OSTINATO
    juce::StringArray pats;
    for (auto& p : kPatterns) pats.add (p.name);
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "pattern", 1 }, "Pattern", pats, 0));
    layout.add (unitParam ("intensity", "Intensity", 0.70f, [] (float v, int)
    {
        const int tier = 1 + (v >= 0.34f ? 1 : 0) + (v >= 0.67f ? 1 : 0);
        return "L" + juce::String (tier) + " " + juce::String (juce::roundToInt (v * 100.0f)) + "%";
    }));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "latch", 1 }, "Ostinato Play", false));

    // MASTER
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "volume", 1 }, "Volume", juce::NormalisableRange<float> (-24.0f, 6.0f), 0.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
        { return (v > 0 ? "+" : "") + juce::String (v, 1) + "dB"; })));

    // PADS
    for (int i = 0; i < kNumPads; ++i)
    {
        const juce::String n = juce::String ("Pad ") + juce::String (i + 1) + " (" + noteName (kFirstPadNote + i) + juce::String ((kFirstPadNote + i) / 12 - 2) + ")";
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { padParamId (i, "tune"), 1 }, n + " Tune", juce::NormalisableRange<float> (-12.0f, 12.0f, 0.01f), 0.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
            { return (v > 0.005f ? "+" : "") + juce::String (v, 1) + "st"; })));
        layout.add (unitParam (padParamId (i, "decay"), n + " Decay", 0.5f, [] (float v, int)
            { return "x" + juce::String (padDecayMul (v), 2); }));
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { padParamId (i, "level"), 1 }, n + " Level", juce::NormalisableRange<float> (-30.0f, 6.0f, 0.1f), 0.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
            { return (v > 0 ? "+" : "") + juce::String (v, 1) + "dB"; })));
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { padParamId (i, "pan"), 1 }, n + " Pan", juce::NormalisableRange<float> (-1.0f, 1.0f, 0.01f), 0.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
            {
                if (std::abs (v) < 0.01f) return juce::String ("C");
                return (v < 0 ? "L" : "R") + juce::String (juce::roundToInt (std::abs (v) * 100.0f));
            })));
    }
    return layout;
}

DrumaticsAudioProcessor::DrumaticsAudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "DRUMATICS", createLayout())
{
    for (auto& p : pendingHit) p.store (-1.0f);
    for (auto& s : hitSerial) s.store (0);
    for (auto& v : hitVel) v.store (0.0f);
    events.reserve (512);
    future.reserve (256);
}

bool DrumaticsAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

const juce::String DrumaticsAudioProcessor::getProgramName (int index)
{
    if (juce::isPositiveAndBelow (index, kNumPresets))
        return juce::String (kStyles[kPresets[index].style].name) + " - " + kPresets[index].name;
    return {};
}

int DrumaticsAudioProcessor::getStyleIndex() const
{
    return juce::jlimit (0, kNumStyles - 1, (int) apvts.getRawParameterValue ("style")->load());
}

int DrumaticsAudioProcessor::getPatternIndex() const
{
    return juce::jlimit (0, kNumPatterns - 1, (int) apvts.getRawParameterValue ("pattern")->load());
}

void DrumaticsAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    voices.prepare ((float) sr);
    glue.prepare ((float) sr);
    preDelay.clear();
    reverb.setSampleRate (sr);
    reverb.reset();
    sendBuf.setSize (2, samplesPerBlock * 2);
    toneL.reset(); toneR.reset(); hpL.reset(); hpR.reset();
    hpL.set (24.0f, 0.7f, (float) sr); hpR.set (24.0f, 0.7f, (float) sr);
    for (auto* s : { &sVolume, &sDist, &sHall, &sWidth }) s->reset (sr, 0.05);
    sVolume.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("volume")->load()));
    sDist.setCurrentAndTargetValue (apvts.getRawParameterValue ("distance")->load());
    sHall.setCurrentAndTargetValue (apvts.getRawParameterValue ("hall")->load());
    sWidth.setCurrentAndTargetValue (apvts.getRawParameterValue ("width")->load());
    limGain = 1.0f;
    limRelease = 1.0f - std::exp (-1.0f / (0.12f * (float) sr));
    future.clear();
    internalPpq = 0.0;
    lastPlaying = -1;
}

void DrumaticsAudioProcessor::triggerPadFromUI (int pad, float velocity)
{
    if (juce::isPositiveAndBelow (pad, kNumPads))
        pendingHit[(size_t) pad].store (juce::jlimit (0.05f, 1.0f, velocity));
}

void DrumaticsAudioProcessor::setLatch (bool on) { setParam ("latch", on ? 1.0f : 0.0f); }

void DrumaticsAudioProcessor::fillContext (double bpm)
{
    auto P = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    ctx.style = &kStyles[getStyleIndex()];
    ctx.sampleRate = (float) sr;
    ctx.size = P ("size"); ctx.power = P ("power"); ctx.ensemble = P ("ensemble");
    ctx.tension = P ("tension"); ctx.tone = P ("tone");
    ctx.sub = P ("sub"); ctx.tail = P ("tail"); ctx.width = P ("width");
    ctx.bpm = (float) bpm;
    for (int i = 0; i < kNumPads; ++i)
    {
        ctx.padTune[i]  = apvts.getRawParameterValue (padParamId (i, "tune"))->load();
        ctx.padDecay[i] = padDecayMul (apvts.getRawParameterValue (padParamId (i, "decay"))->load());
        ctx.padLevel[i] = juce::Decibels::decibelsToGain (apvts.getRawParameterValue (padParamId (i, "level"))->load(), -29.9f);
        ctx.padPan[i]   = apvts.getRawParameterValue (padParamId (i, "pan"))->load();
    }
}

void DrumaticsAudioProcessor::hit (int pad, float vel)
{
    voices.trigger (ctx, pad, vel);
    hitVel[(size_t) pad].store (vel);
    hitSerial[(size_t) pad].fetch_add (1);
}

void DrumaticsAudioProcessor::handleMidi (const juce::MidiMessage& m, std::vector<Event>& evs, int offset)
{
    if (m.isNoteOn())
    {
        const int n = m.getNoteNumber();
        const int rel = n - kFirstPadNote;
        if (rel >= 0 && rel < kNumPads * 2)
            evs.push_back ({ offset, rel % kNumPads, m.getFloatVelocity() });
        else if (n >= kFirstPatternNote && n < kFirstPatternNote + kNumPatterns)
        {
            heldPatternNote = n;
            heldPatternVel = 0.6f + 0.4f * m.getFloatVelocity();
        }
    }
    else if (m.isNoteOff())
    {
        if (m.getNoteNumber() == heldPatternNote) heldPatternNote = -1;
    }
    else if (m.isControllerOfType (1)) modWheel = (float) m.getControllerValue() / 127.0f;
    else if (m.isAllNotesOff() || m.isAllSoundOff()) { heldPatternNote = -1; if (m.isAllSoundOff()) voices.allOff(); }
}

// ----------------------------------------------------------------------------
//  OSTINATO: genera eventos del patrón dentro del bloque (sincronizado al DAW)
// ----------------------------------------------------------------------------
void DrumaticsAudioProcessor::runSequencer (int n, std::vector<Event>& evs)
{
    bool hostPlaying = false;
    double hostPpq = 0.0;
    bpmNow = 120.0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpmNow = juce::jlimit (30.0, 300.0, *b);
            if (pos->getIsPlaying())
                if (auto ppq = pos->getPpqPosition()) { hostPlaying = true; hostPpq = *ppq; }
        }

    const bool latch = apvts.getRawParameterValue ("latch")->load() > 0.5f;
    const int playing = heldPatternNote >= 0 ? heldPatternNote - kFirstPatternNote : (latch ? getPatternIndex() : -1);
    const float intensity = juce::jlimit (0.0f, 1.0f, apvts.getRawParameterValue ("intensity")->load() + modWheel);
    uiIntensity.store (intensity);

    const double samplesPerBeat = sr * 60.0 / bpmNow;
    const double blockPpq = (double) n / samplesPerBeat;

    if (playing != lastPlaying && playing >= 0 && ! hostPlaying)
        internalPpq = -1.0e-9;   // arranca justo en el paso 0
    lastPlaying = playing;

    const double startPpq = hostPlaying ? hostPpq : internalPpq;
    const double endPpq = startPpq + blockPpq;
    if (! hostPlaying) internalPpq = endPpq;

    uiPattern.store (playing);
    if (playing < 0) { uiStep.store (-1); return; }

    const auto& pat = kPatterns[playing];
    const int spb = pat.stepsPerBeat;
    const int tier = 1 + (intensity >= 0.34f ? 1 : 0) + (intensity >= 0.67f ? 1 : 0);
    const float velScale = (playing == heldPatternNote - kFirstPatternNote ? heldPatternVel : 1.0f) * (0.6f + 0.4f * intensity);

    auto k = (int64_t) std::ceil (startPpq * spb - 1.0e-7);
    for (;; ++k)
    {
        const double stepPpq = (double) k / spb;
        if (stepPpq >= endPpq) break;
        const int offset = juce::jlimit (0, n - 1, (int) std::lround ((stepPpq - startPpq) * samplesPerBeat));
        const int idx = (int) (((k % pat.length) + pat.length) % pat.length);
        uiStep.store (idx);
        for (int r = 0; r < pat.numRows; ++r)
        {
            const auto info = decodeStep (pat.rows[r].steps[idx]);
            if (info.tier == 0 || info.tier > tier) continue;
            const float v = juce::jlimit (0.05f, 1.0f, info.vel * velScale);
            evs.push_back ({ offset, pat.rows[r].pad, v });
            if (info.roll)   // fusa extra a mitad del paso
                future.push_back ({ offset + (int) (samplesPerBeat / spb * 0.5), pat.rows[r].pad, v * 0.8f });
        }
    }
}

void DrumaticsAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();
    if (buffer.getNumChannels() < 2) return;
    if (sendBuf.getNumSamples() < n) sendBuf.setSize (2, n, false, false, true);

    // ---- eventos del bloque: futuros (redobles) + UI + MIDI + secuenciador
    events.clear();
    for (int i = 0; i < kNumPads; ++i)
    {
        const float v = pendingHit[(size_t) i].exchange (-1.0f);
        if (v > 0.0f) events.push_back ({ 0, i, v });
    }
    for (const auto meta : midi)
        handleMidi (meta.getMessage(), events, juce::jlimit (0, n - 1, meta.samplePosition));
    runSequencer (n, events);
    // redobles pendientes (offsets relativos a este bloque)
    for (auto it = future.begin(); it != future.end();)
    {
        if (it->offset < n) { events.push_back (*it); it = future.erase (it); }
        else { it->offset -= n; ++it; }
    }
    std::stable_sort (events.begin(), events.end(), [] (const Event& a, const Event& b) { return a.offset < b.offset; });

    fillContext (bpmNow);
    const StyleDef& st = *ctx.style;

    // ---- parámetros de bus
    auto P = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    const float tone = P ("tone"), grit = P ("grit"), power = P ("power"), glueAmt = P ("glue");
    sDist.setTargetValue (P ("distance"));
    sHall.setTargetValue (P ("hall"));
    sWidth.setTargetValue (P ("width"));
    sVolume.setTargetValue (juce::Decibels::decibelsToGain (P ("volume")));
    const float distNow = sDist.getTargetValue();

    const float cutoff = 900.0f * std::exp2 (tone * 4.6f) * (1.0f - 0.55f * distNow);
    toneL.set (cutoff, 0.6f, (float) sr); toneR.set (cutoff, 0.6f, (float) sr);
    const float drv = st.drive * 0.75f + power * 0.32f;
    const float pre = 1.0f + drv * drv * 7.0f;
    const float preNorm = 1.0f / std::tanh (pre);
    const float bits = 16.0f - grit * 11.0f;
    const float q = std::exp2 (bits - 1.0f);
    const float crushRate = 1.0f - grit * 0.82f;     // fracción de la frecuencia de muestreo
    const float gritMix = juce::jmin (1.0f, grit * 1.6f);
    const int preDelaySamples = (int) ((0.006 + distNow * 0.085) * sr);

    juce::Reverb::Parameters rp;
    rp.roomSize = juce::jlimit (0.1f, 0.98f, st.roomSize * (0.88f + 0.12f * ctx.size));
    rp.damping = juce::jlimit (0.0f, 1.0f, st.damping + distNow * 0.25f);
    rp.wetLevel = 1.0f; rp.dryLevel = 0.0f; rp.width = 1.0f; rp.freezeMode = 0.0f;
    reverb.setParameters (rp);

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getWritePointer (1);
    float* SL = sendBuf.getWritePointer (0);
    float* SR = sendBuf.getWritePointer (1);
    const float styleGain = st.gain;

    size_t ev = 0;
    int active = 0;
    for (int i = 0; i < n; ++i)
    {
        while (ev < events.size() && events[ev].offset <= i) { hit (events[ev].pad, events[ev].vel); ++ev; }

        float l = 0.0f, r = 0.0f;
        voices.render (l, r, (float) sr, active);
        l *= 0.55f * styleGain; r *= 0.55f * styleGain;

        // TONE + limpieza de graves extremos
        l = hpL.process (toneL.process (l, LP), HP);
        r = hpR.process (toneR.process (r, LP), HP);

        // GRIT: bitcrush + reducción de muestreo
        if (gritMix > 0.001f)
        {
            crushPhase += crushRate;
            if (crushPhase >= 1.0f)
            {
                crushPhase -= 1.0f;
                crushHoldL = std::round (l * q) / q;
                crushHoldR = std::round (r * q) / q;
            }
            l += (crushHoldL - l) * gritMix;
            r += (crushHoldR - r) * gritMix;
        }

        // POWER: saturación de bus
        l = std::tanh (l * pre) * preNorm * kHeadroom;
        r = std::tanh (r * pre) * preNorm * kHeadroom;

        // GLUE
        glue.process (l, r, glueAmt);

        // DISTANCE: menos directo, más pre-delay hacia el HALL
        const float dist = sDist.getNextValue();
        const float hall = sHall.getNextValue();
        float dl, dr;
        preDelay.process (l, r, preDelaySamples, dl, dr);
        const float send = hall * (0.25f + st.roomMix * 0.9f) * (0.55f + dist * 0.9f);
        SL[i] = dl * send; SR[i] = dr * send;
        const float dry = 1.0f - dist * 0.6f;
        L[i] = l * dry; R[i] = r * dry;
    }
    for (; ev < events.size(); ++ev) hit (events[ev].pad, events[ev].vel);

    reverb.processStereo (SL, SR, n);

    float peak = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        float l = L[i] + SL[i] * 0.42f;
        float r = R[i] + SR[i] * 0.42f;

        // WIDTH (M/S)
        const float w = sWidth.getNextValue();
        const float m = 0.5f * (l + r), s = 0.5f * (l - r) * (0.4f + w * 1.2f);
        l = m + s; r = m - s;

        const float vol = sVolume.getNextValue();
        l *= vol; r *= vol;

        // limitador de pico (ataque instantáneo, release ~120 ms), techo -0.5 dBFS
        const float a = std::max (std::abs (l), std::abs (r));
        dbgPreLimPeak = std::max (dbgPreLimPeak, a);
        const float target = a > 0.944f ? 0.944f / a : 1.0f;
        limGain = target < limGain ? target : limGain + (1.0f - limGain) * limRelease;
        l *= limGain; r *= limGain;
        L[i] = l; R[i] = r;

        const float pk = std::max (std::abs (l), std::abs (r));
        peak = std::max (peak, pk);
        seismoAcc = std::max (seismoAcc, pk);
        if (++seismoCount >= 128)
        {
            const int w2 = seismoWrite.load();
            seismo[(size_t) w2] = seismoAcc;
            seismoWrite.store ((w2 + 1) % kSeismoSize);
            seismoAcc = 0.0f; seismoCount = 0;
        }
    }

    activeVoices.store (active);
    outLevel.store (juce::jmax (peak, outLevel.load() * 0.85f));
}

void DrumaticsAudioProcessor::copySeismo (float* dest, int num) const
{
    const int w = seismoWrite.load();
    for (int i = 0; i < num; ++i)
        dest[i] = seismo[(size_t) (((w - num + i) % kSeismoSize + kSeismoSize) % kSeismoSize)];
}

// ============================================================================
void DrumaticsAudioProcessor::setParam (const juce::String& id, float value)
{
    if (auto* p = apvts.getParameter (id))
        p->setValueNotifyingHost (p->convertTo0to1 (value));
}

void DrumaticsAudioProcessor::loadPreset (int index)
{
    if (! juce::isPositiveAndBelow (index, kNumPresets)) return;
    const auto& p = kPresets[index];
    currentPreset = index;
    presetName = p.name;
    setParam ("style", (float) p.style);
    setParam ("size", p.size);       setParam ("power", p.power);     setParam ("ensemble", p.ensemble);
    setParam ("distance", p.distance); setParam ("tension", p.tension); setParam ("tone", p.tone);
    setParam ("grit", p.grit);       setParam ("sub", p.sub);         setParam ("tail", p.tail);
    setParam ("width", p.width);     setParam ("hall", p.hall);       setParam ("glue", p.glue);
    setParam ("pattern", (float) p.pattern);
    setParam ("intensity", p.intensity);
    for (int i = 0; i < kNumPads; ++i)
    {
        setParam (padParamId (i, "tune"), 0.0f);
        setParam (padParamId (i, "decay"), 0.5f);
        setParam (padParamId (i, "level"), 0.0f);
        setParam (padParamId (i, "pan"), 0.0f);
    }
}

void DrumaticsAudioProcessor::mutate()
{
    auto jitter = [this] (const char* id, float amount, float lo = 0.0f, float hi = 1.0f)
    {
        const float v = apvts.getRawParameterValue (id)->load();
        setParam (id, juce::jlimit (lo, hi, v + (rng.nextFloat() * 2.0f - 1.0f) * amount));
    };
    jitter ("size", 0.25f, 0.2f, 0.95f);
    jitter ("power", 0.25f, 0.2f, 0.9f);
    jitter ("ensemble", 0.35f);
    jitter ("distance", 0.25f, 0.0f, 0.8f);
    jitter ("tension", 0.3f);
    jitter ("tone", 0.2f, 0.3f, 0.9f);
    jitter ("grit", 0.15f, 0.0f, 0.5f);
    jitter ("sub", 0.25f);
    jitter ("tail", 0.25f, 0.2f, 0.9f);
    jitter ("width", 0.2f, 0.3f, 0.9f);
    jitter ("hall", 0.2f, 0.15f, 0.85f);
    if (rng.nextFloat() < 0.4f) setParam ("pattern", (float) rng.nextInt (kNumPatterns));
    for (int i = 0; i < kNumPads; ++i)
        if (rng.nextFloat() < 0.35f)
            setParam (padParamId (i, "tune"), (float) rng.nextInt (juce::Range<int> (-3, 4)));
    presetName = juce::String (kPresets[currentPreset].name) + " *";
}

void DrumaticsAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", currentPreset, nullptr);
    state.setProperty ("presetName", presetName, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}

void DrumaticsAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto state = juce::ValueTree::fromXml (*xml);
            currentPreset = juce::jlimit (0, kNumPresets - 1, (int) state.getProperty ("preset", 0));
            presetName = state.getProperty ("presetName", kPresets[currentPreset].name).toString();
            apvts.replaceState (state);
        }
}

juce::AudioProcessorEditor* DrumaticsAudioProcessor::createEditor() { return new DrumaticsAudioProcessorEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DrumaticsAudioProcessor(); }

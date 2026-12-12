#pragma once
// ============================================================================
//  VALPODELICA MUSIC · DRUMATICS — DSP
//  Voces de percusión (cuerpo + modos + ruido + click + sub + swell),
//  gestor de voces con ENSEMBLE (varios "músicos" por golpe) y utilidades de bus.
// ============================================================================
#include <cmath>
#include <array>
#include <cstdint>
#include <algorithm>
#include "Styles.h"

namespace drumatics
{
constexpr float kTwoPi = 6.28318530718f;

// --- tabla de seno compartida (rápida y suficiente para percusión)
struct SineTable
{
    static constexpr int N = 4096;
    float t[N + 1];
    SineTable() { for (int i = 0; i <= N; ++i) t[i] = std::sin (kTwoPi * (float) i / (float) N); }
    inline float operator() (float phase01) const
    {
        const float x = phase01 * (float) N;
        const int i = (int) x;
        const float f = x - (float) i;
        return t[i & (N - 1)] + f * (t[(i & (N - 1)) + 1] - t[i & (N - 1)]);
    }
};
inline const SineTable& sine() { static const SineTable s; return s; }

struct Rng
{
    uint32_t s = 0x9E3779B9u;
    inline float white() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (int32_t) s * (1.0f / 2147483648.0f); }
    inline float uni() { return 0.5f + 0.5f * white(); }
};

inline float t60Coef (float seconds, float sr) { return seconds <= 0.0f ? 0.0f : std::exp (-6.9f / (std::max (0.002f, seconds) * sr)); }

// --- SVF TPT (Zavalishin)
struct Svf
{
    float g = 0, k = 1, a1 = 0, a2 = 0, a3 = 0, ic1 = 0, ic2 = 0;
    void set (float hz, float q, float sr)
    {
        hz = std::clamp (hz, 20.0f, sr * 0.45f);
        g = std::tan (3.14159265f * hz / sr); k = 1.0f / std::max (0.3f, q);
        a1 = 1.0f / (1.0f + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }
    void reset() { ic1 = ic2 = 0; }
    // devuelve LP, BP, HP según tipo
    inline float process (float x, int type)
    {
        const float v3 = x - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1; ic2 = 2.0f * v2 - ic2;
        if (type == LP) return v2;
        if (type == BP) return v1 * k;
        return x - k * v1 - v2;
    }
};

// ----------------------------------------------------------------------------
//  Parámetros globales que afectan cómo nace cada golpe
// ----------------------------------------------------------------------------
struct HitContext
{
    const StyleDef* style = &kStyles[0];
    float sampleRate = 48000.0f;
    float size = 0.5f, power = 0.5f, ensemble = 0.3f, tension = 0.4f, tone = 0.6f;
    float sub = 0.3f, tail = 0.5f, width = 0.5f;
    float bpm = 120.0f;
    float padTune[kNumPads] {}, padDecay[kNumPads] {}, padLevel[kNumPads] {}, padPan[kNumPads] {};
};

// ----------------------------------------------------------------------------
//  Una voz = un golpe de un músico
// ----------------------------------------------------------------------------
class HitVoice
{
public:
    bool active = false;
    int pad = -1;
    uint64_t age = 0;

    void start (const HitContext& c, int padIndex, float velocity, int delaySamples,
                float detuneCents, float panOffset, Rng& rng, float levelScale = 1.0f, bool lead = true)
    {
        const PadDef& p = padDef (*c.style, padIndex);
        const StyleDef& st = *c.style;
        const float sr = c.sampleRate;
        pad = padIndex;
        active = true;
        delay = delaySamples;
        t = 0;
        rng.s ^= (uint32_t) (padIndex * 7919 + delaySamples * 31 + 1);
        noiseRng.s = rng.s | 1u;

        // ---- afinación: mundo + SIZE + pad + detune de ensemble
        const float sizeSemis = (0.5f - c.size) * 10.0f;
        const float semis = st.tune + sizeSemis + c.padTune[padIndex] + detuneCents * 0.01f;
        const float tuneMul = std::exp2 (semis / 12.0f);
        f0 = p.freq * tuneMul;

        // ---- decays: mundo × SIZE × TAIL × pad
        const float decMul = std::clamp (st.decay * (0.6f + c.size * 0.9f) * (0.45f + c.tail * 1.3f), 0.2f, 2.6f) * c.padDecay[padIndex];

        // ---- caída de pitch (TENSION)
        drop = 1.0f + (p.drop - 1.0f) * st.sweep * (0.35f + c.tension * 1.6f);
        pitchEnv = 1.0f;
        pitchCoef = std::exp (-1.0f / (std::max (0.003f, p.sweep * (0.7f + c.size * 0.6f)) * sr));

        const float vel = 0.25f + 0.75f * velocity;
        const float velTone = 0.55f + 0.45f * velocity;   // más fuerte = más brillo
        gain = vel * c.padLevel[padIndex] * levelScale;

        // cuerpo
        bodyLvl = p.body * st.body;
        bodyEnv = 1.0f;
        bodyCoef = t60Coef (std::min (7.0f, p.bodyDecay * decMul), sr);
        bodyPh = 0.0f;

        // modos
        const float stretch = p.metallic ? (st.inharm * 0.12f + c.tension * 0.06f) : 0.0f;
        numModes = 0;
        for (int k = 0; k < 4; ++k)
        {
            if (p.modeRatio[k] <= 0.0f) continue;
            const float r = p.modeRatio[k] * (1.0f + stretch * (float) k * (float) k);
            const float hz = f0 * r;
            if (hz > sr * 0.42f) continue;
            auto& m = modes[numModes++];
            m.inc = hz / sr;
            m.ph = rng.uni();
            m.env = 1.0f;
            m.coef = t60Coef (std::min (12.0f, p.modeDecay[k] * decMul * (p.metallic ? (0.8f + c.tension * 0.5f) : 1.0f)), sr);
            m.lvl = p.modeLevel[k] * (p.metallic ? st.metal : 1.0f) * (0.6f + 0.4f * velTone);
        }

        // ruido
        noiseLvl = p.noise * st.noise;
        noiseEnv = 1.0f;
        noiseCoef = t60Coef (p.noiseDecay * std::sqrt (decMul), sr);
        noiseType = p.noiseType;
        noiseHz = p.noiseHz * st.bright * velTone * (0.6f + c.tone * 0.8f);
        noiseQ = p.noiseQ;
        svf.reset();
        svf.set (noiseHz, noiseQ, sr);

        // click / transiente (POWER)
        clickLvl = p.click * (0.4f + c.power * 1.2f) * velTone;
        clickEnv = 1.0f;
        clickCoef = std::exp (-1.0f / (0.0012f * sr));
        transient = 1.0f + c.power * 1.4f;
        transCoef = std::exp (-1.0f / (0.012f * sr));
        transEnv = 1.0f;

        // capa sub
        subLvl = lead ? p.sub * std::min (1.2f, st.subBase + c.sub) * 0.9f : 0.0f;   // el sub lo toca solo el músico principal
        subEnv = 1.0f;
        subCoef = t60Coef (std::min (7.0f, std::max (0.6f, p.bodyDecay * 1.4f) * decMul), sr);
        subPh = 0.0f;
        subF = std::clamp (f0 * 0.5f, 28.0f, 55.0f);

        // swell invertido (sincronizado al tempo)
        swellLen = p.swellBeats > 0.0f ? (int) (p.swellBeats * 60.0f / std::max (40.0f, c.bpm) * sr) : 0;
        swellUpdate = 0;

        // paneo
        const float pan = std::clamp (p.pan * (0.4f + c.width * 0.8f) + c.padPan[padIndex] + panOffset, -1.0f, 1.0f);
        const float a = (pan + 1.0f) * 0.25f * 3.14159265f;
        panL = std::cos (a) * 1.41421356f;
        panR = std::sin (a) * 1.41421356f;

        attack = 0.0f;
        attackInc = 1.0f / (0.0006f * sr);
    }

    // suma la voz en l/r; devuelve false si terminó
    inline void render (float& l, float& r, float sr)
    {
        if (delay > 0) { --delay; return; }
        const auto& S = sine();
        float out = 0.0f;

        if (swellLen > 0)
        {
            // crece hasta el golpe, luego un corte rápido
            if (t < swellLen)
            {
                const float x = (float) t / (float) swellLen;
                const float env = x * x * x;
                if (--swellUpdate <= 0)
                {
                    swellUpdate = 32;
                    svf.set (noiseHz * std::exp2 (x * 4.6f), noiseQ + x * 2.0f, sr);
                }
                float n = svf.process (noiseRng.white(), noiseType) * noiseLvl;
                float m = 0.0f;
                for (int k = 0; k < numModes; ++k)
                {
                    auto& md = modes[k];
                    md.ph += md.inc * (0.85f + 0.3f * x); if (md.ph >= 1.0f) md.ph -= 1.0f;
                    m += S (md.ph) * md.lvl;
                }
                out = (n + m * 1.6f) * env * 1.4f;
            }
            else
            {
                const int k = t - swellLen;
                const float fade = 1.0f - (float) k / (0.006f * sr);
                if (fade <= 0.0f) { active = false; return; }
                float n = svf.process (noiseRng.white(), noiseType) * noiseLvl;
                out = n * fade * 1.4f;
            }
            ++t;
            out *= gain;
            l += out * panL; r += out * panR;
            return;
        }

        // ---- caída de pitch
        pitchEnv *= pitchCoef;
        const float pm = 1.0f + (drop - 1.0f) * pitchEnv;

        // ---- cuerpo (seno levemente saturado)
        bodyPh += f0 * pm / sr; if (bodyPh >= 1.0f) bodyPh -= 1.0f;
        float body = S (bodyPh);
        body = (body * 1.6f) / (1.0f + std::abs (body * 1.6f)) * 1.25f;
        out += body * bodyEnv * bodyLvl;
        bodyEnv *= bodyCoef;

        // ---- modos
        const float pmModes = 1.0f + (pm - 1.0f) * 0.35f;
        for (int k = 0; k < numModes; ++k)
        {
            auto& md = modes[k];
            md.ph += md.inc * pmModes; if (md.ph >= 1.0f) md.ph -= 1.0f;
            out += S (md.ph) * md.env * md.lvl;
            md.env *= md.coef;
        }

        // ---- ruido filtrado
        if (noiseEnv > 0.0f)
        {
            out += svf.process (noiseRng.white(), noiseType) * noiseEnv * noiseLvl;
            noiseEnv *= noiseCoef;
            if (noiseEnv < 1.0e-5f) noiseEnv = 0.0f;
        }

        // ---- click
        if (clickEnv > 0.0f)
        {
            const float c = noiseRng.white() * 0.6f + S (std::fmod ((float) t * 3100.0f / sr, 1.0f)) * 0.7f;
            out += c * clickEnv * clickLvl;
            clickEnv *= clickCoef;
            if (clickEnv < 1.0e-5f) clickEnv = 0.0f;
        }

        // ---- transiente (POWER): sobre-impulso de los primeros ms
        out *= 1.0f + (transient - 1.0f) * transEnv;
        transEnv *= transCoef;

        // ---- sub
        if (subLvl > 0.0f)
        {
            const float sp = 1.0f + 1.2f * pitchEnv;
            subPh += subF * sp / sr; if (subPh >= 1.0f) subPh -= 1.0f;
            out += S (subPh) * subEnv * subLvl;
            subEnv *= subCoef;
        }

        // ---- micro ataque anti-click
        if (attack < 1.0f) { attack += attackInc; out *= std::min (1.0f, attack); }

        ++t;
        out *= gain;
        l += out * panL; r += out * panR;

        if ((t & 255) == 0 && level() < 6.0e-5f) active = false;   // -84 dB: la sala cubre el resto
    }

    float level() const
    {
        if (delay > 0) return 1.0f;
        float e = bodyEnv * bodyLvl + noiseEnv * noiseLvl + subEnv * subLvl + clickEnv * clickLvl;
        for (int k = 0; k < numModes; ++k) e += modes[k].env * modes[k].lvl;
        if (swellLen > 0 && t < swellLen + 1000) e = 1.0f;
        return e * gain;
    }

private:
    struct Mode { float inc = 0, ph = 0, env = 0, coef = 0, lvl = 0; };
    Mode modes[4];
    int numModes = 0;
    int delay = 0, t = 0;
    float f0 = 100, drop = 1, pitchEnv = 0, pitchCoef = 0;
    float bodyLvl = 0, bodyEnv = 0, bodyCoef = 0, bodyPh = 0;
    float noiseLvl = 0, noiseEnv = 0, noiseCoef = 0, noiseHz = 1000, noiseQ = 0.7f;
    int noiseType = BP;
    float clickLvl = 0, clickEnv = 0, clickCoef = 0;
    float transient = 1, transEnv = 0, transCoef = 0;
    float subLvl = 0, subEnv = 0, subCoef = 0, subPh = 0, subF = 40;
    int swellLen = 0, swellUpdate = 0;
    float gain = 1, panL = 1, panR = 1, attack = 1, attackInc = 1;
    Svf svf;
    Rng noiseRng;
};

// ----------------------------------------------------------------------------
//  Gestor de voces con ENSEMBLE
// ----------------------------------------------------------------------------
class VoiceManager
{
public:
    static constexpr int kMaxVoices = 128;

    void prepare (float) { for (auto& v : voices) v.active = false; }

    // dispara un golpe; ENSEMBLE lo convierte en 1-8 músicos
    void trigger (const HitContext& c, int pad, float velocity)
    {
        const PadDef& p = padDef (*c.style, pad);
        int players = 1 + (int) std::lround (c.ensemble * 7.0f);
        if (p.swellBeats > 0.0f) players = 1;                  // el swell es uno solo
        if (pad == 0 || pad == 1) players = std::min (players, 3); // impactos: capas, no ejército

        const float eg = 1.0f / std::sqrt (1.0f + 0.35f * (float) (players - 1));
        const float spreadSec = 0.004f + c.ensemble * 0.028f;
        const float detune = c.ensemble * 28.0f;
        for (int i = 0; i < players; ++i)
        {
            HitVoice& v = allocate();
            const bool lead = i == 0;
            const int d = lead ? 0 : (int) (rng.uni() * spreadSec * c.sampleRate);
            const float cents = lead ? 0.0f : rng.white() * detune;
            const float pan = lead ? 0.0f : rng.white() * c.width * 0.85f;
            const float vel = lead ? velocity : velocity * (0.55f + 0.35f * rng.uni());
            v.start (c, pad, vel, d, cents, pan, rng, eg, lead);
            v.age = ++counter;
        }
    }

    inline void render (float& l, float& r, float sr, int& activeCount)
    {
        activeCount = 0;
        for (auto& v : voices)
            if (v.active) { v.render (l, r, sr); ++activeCount; }
    }

    void allOff() { for (auto& v : voices) v.active = false; }

private:
    HitVoice& allocate()
    {
        for (auto& v : voices) if (! v.active) return v;
        // robar la más débil (o la más vieja si empatan)
        HitVoice* best = &voices[0];
        float bestLvl = 1.0e9f;
        for (auto& v : voices)
        {
            const float lv = v.level() + (float) (counter - v.age) * -1.0e-6f;
            if (lv < bestLvl) { bestLvl = lv; best = &v; }
        }
        return *best;
    }

    std::array<HitVoice, kMaxVoices> voices;
    Rng rng;
    uint64_t counter = 0;
};

// ----------------------------------------------------------------------------
//  Compresor de bus (GLUE)
// ----------------------------------------------------------------------------
struct Glue
{
    float env = 0, atk = 0, rel = 0;
    void prepare (float sr) { atk = std::exp (-1.0f / (0.008f * sr)); rel = std::exp (-1.0f / (0.16f * sr)); env = 0; }
    inline void process (float& l, float& r, float amount)
    {
        if (amount <= 0.001f) return;
        const float x = std::max (std::abs (l), std::abs (r));
        env = x > env ? atk * env + (1 - atk) * x : rel * env + (1 - rel) * x;
        const float thr = 0.22f - amount * 0.13f;            // ~ -13 … -21 dB
        const float ratio = 1.5f + amount * 5.0f;
        float g = 1.0f;
        if (env > thr) g = std::pow (env / thr, 1.0f / ratio - 1.0f);
        const float makeup = 1.0f + amount * 0.6f;
        l *= g * makeup; r *= g * makeup;
    }
};

// ----------------------------------------------------------------------------
//  Línea de pre-delay (DISTANCE)
// ----------------------------------------------------------------------------
struct PreDelay
{
    std::array<float, 16384> bl {}, br {};
    int w = 0;
    inline void process (float inL, float inR, int delay, float& outL, float& outR)
    {
        bl[(size_t) w] = inL; br[(size_t) w] = inR;
        const int rIdx = (w - delay) & 16383;
        outL = bl[(size_t) rIdx]; outR = br[(size_t) rIdx];
        w = (w + 1) & 16383;
    }
    void clear() { bl.fill (0); br.fill (0); }
};
} // namespace drumatics

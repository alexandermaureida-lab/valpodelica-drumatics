#pragma once
// ============================================================================
//  VALPODELICA MUSIC · DRUMATICS — Cinematic Percussion Engine
//  Kit de 12 pads, 9 mundos sonoros (INDIA con kit propio), 10 patrones (OSTINATO) y 27 presets.
//  Todo es síntesis: cuerpo con caída de pitch + modos resonantes + ruido + click.
// ============================================================================

namespace drumatics
{
constexpr int kNumPads = 12;
constexpr int kFirstPadNote = 36;      // C1 … B1 (se repite en C2 … B2)
constexpr int kFirstPatternNote = 60;  // C3 … A3 = patrones 1-10 (mientras se mantiene la tecla)

enum NoiseType { LP = 0, BP = 1, HP = 2 };

// ---------------------------------------------------------------------------
//  Definición de un instrumento (pad). Tiempos de decay = T60 en segundos.
// ---------------------------------------------------------------------------
struct PadDef
{
    const char* name;
    const char* tag;
    float freq;          // frecuencia del cuerpo (Hz)
    float drop;          // multiplicador inicial de pitch (caída hacia freq)
    float sweep;         // constante de tiempo de la caída (s)
    float bodyDecay;     // T60 del cuerpo
    float body;          // nivel del cuerpo
    float modeRatio[4];  // modos (parciales) relativos a freq; 0 = sin modo
    float modeDecay[4];
    float modeLevel[4];
    bool  metallic;      // los modos se estiran con TENSION y el mundo FUNDICION
    float noise, noiseDecay, noiseHz, noiseQ;
    int   noiseType;
    float click;
    float swellBeats;    // >0: swell invertido de N tiempos (llega al golpe)
    float sub;           // cuánto le afecta la perilla SUB
    float pan;
};

inline constexpr PadDef kPads[kNumPads] = {
    // name        tag              freq  drop  sweep  bDec  body   modes ratio                  modes decay              modes level            metal  noise nDec  nHz    nQ   type click swell sub  pan
    { "IMPACTO",  "TRAILER HIT",    46.f, 3.2f, 0.05f, 2.4f, 1.00f, { 2.76f, 5.40f, 8.93f, 13.3f }, { 1.6f, 1.1f, 0.7f, 0.5f }, { 0.22f, 0.16f, 0.12f, 0.08f }, true,  0.85f, 0.55f, 2600.f, 0.7f, LP, 0.70f, 0.f, 1.0f,  0.00f },
    { "BOOM",     "SUB DROP",       36.f, 4.0f, 0.09f, 3.6f, 1.00f, { 0, 0, 0, 0 },               { 0, 0, 0, 0 },             { 0, 0, 0, 0 },                false, 0.15f, 0.30f,  380.f, 0.7f, LP, 0.25f, 0.f, 1.0f,  0.00f },
    { "TAIKO",    "ODAIKO",         70.f, 1.7f, 0.03f, 1.0f, 1.00f, { 1.59f, 2.14f, 2.30f, 0 },   { 0.55f, 0.35f, 0.28f, 0 }, { 0.40f, 0.25f, 0.15f, 0 },    false, 0.45f, 0.13f,  900.f, 1.0f, BP, 0.50f, 0.f, 0.6f,  0.00f },
    { "BOMBO",    "LEGUERO",        56.f, 1.4f, 0.04f, 1.3f, 0.95f, { 1.59f, 2.14f, 0, 0 },       { 0.60f, 0.40f, 0, 0 },     { 0.30f, 0.18f, 0, 0 },        false, 0.35f, 0.10f,  600.f, 0.9f, BP, 0.40f, 0.f, 0.5f, -0.10f },
    { "TOM ALTO", "FLOOR HI",      140.f, 1.5f, 0.03f, 0.6f, 0.90f, { 1.59f, 2.14f, 2.65f, 0 },   { 0.40f, 0.30f, 0.20f, 0 }, { 0.35f, 0.22f, 0.12f, 0 },    false, 0.30f, 0.08f, 1500.f, 1.0f, BP, 0.40f, 0.f, 0.0f,  0.35f },
    { "TOM BAJO", "FLOOR LO",       95.f, 1.5f, 0.04f, 0.8f, 0.95f, { 1.59f, 2.14f, 2.65f, 0 },   { 0.50f, 0.35f, 0.25f, 0 }, { 0.35f, 0.22f, 0.12f, 0 },    false, 0.30f, 0.09f, 1100.f, 1.0f, BP, 0.40f, 0.f, 0.3f, -0.35f },
    { "CAJA",     "WAR SNARE",     190.f, 1.3f, 0.02f, 0.2f, 0.55f, { 1.59f, 0, 0, 0 },           { 0.15f, 0, 0, 0 },         { 0.25f, 0, 0, 0 },            false, 1.00f, 0.34f, 3400.f, 0.6f, BP, 0.55f, 0.f, 0.0f,  0.15f },
    { "MADERA",   "STICKS / ARO",  620.f, 1.05f,0.01f, 0.07f,0.65f, { 2.70f, 4.10f, 0, 0 },       { 0.06f, 0.04f, 0, 0 },     { 0.35f, 0.20f, 0, 0 },        false, 0.25f, 0.03f, 4200.f, 0.7f, HP, 0.80f, 0.f, 0.0f,  0.25f },
    { "YUNQUE",   "ANVIL",         520.f, 1.0f, 0.01f, 0.05f,0.30f, { 1.00f, 2.76f, 5.40f, 8.93f },{ 2.6f, 1.7f, 1.0f, 0.6f }, { 0.60f, 0.45f, 0.32f, 0.22f }, true,  0.30f, 0.02f, 6000.f, 0.7f, HP, 1.00f, 0.f, 0.0f, -0.25f },
    { "GONG",     "TAM-TAM",       105.f, 1.0f, 0.01f, 3.0f, 0.25f, { 1.00f, 1.52f, 2.31f, 3.47f },{ 5.5f, 4.5f, 3.4f, 2.6f }, { 0.50f, 0.40f, 0.32f, 0.26f }, true,  0.38f, 2.80f, 3000.f, 0.5f, BP, 0.20f, 0.f, 0.2f,  0.00f },
    { "LATIGO",   "WHIP CRACK",    900.f, 1.4f, 0.01f, 0.03f,0.25f, { 0, 0, 0, 0 },               { 0, 0, 0, 0 },             { 0, 0, 0, 0 },                false, 1.00f, 0.11f, 2200.f, 0.7f, HP, 1.00f, 0.f, 0.0f,  0.00f },
    { "SWELL",    "REVERSE RISE",  220.f, 1.0f, 0.01f, 0.0f, 0.00f, { 1.00f, 1.52f, 2.31f, 0 },   { 0.9f, 0.8f, 0.7f, 0 },    { 0.20f, 0.15f, 0.12f, 0 },    true,  1.00f, 0.25f,  300.f, 0.9f, BP, 0.00f, 2.f, 0.0f,  0.00f },
};


// ---------------------------------------------------------------------------
//  Kit INDIA: los mismos 12 slots (mismo rol en los patrones), otros instrumentos.
//  BAYAN tiene drop < 1: el pitch SUBE (el "ghe" de la tabla).
//  DAYAN usa modos armónicos (1-2-3-4-5): el syahi de la tabla afina sus parciales.
// ---------------------------------------------------------------------------
inline constexpr PadDef kIndiaPads[kNumPads] = {
    // name         tag               freq    drop  sweep  bDec  body   modes ratio                     modes decay                modes level                  metal  noise nDec  nHz    nQ   type click swell sub  pan
    { "DHOL",      "DAGGA / BASS",    62.f,   1.6f, 0.03f, 0.70f, 1.00f, { 1.59f, 2.14f, 0, 0 },         { 0.35f, 0.25f, 0, 0 },     { 0.30f, 0.15f, 0, 0 },        false, 0.50f, 0.08f,  900.f, 1.0f, BP, 0.60f, 0.f, 0.6f,  0.00f },
    { "BAYAN",     "TABLA GHE",       95.f,   0.72f,0.12f, 1.10f, 1.00f, { 2.00f, 3.00f, 0, 0 },         { 0.50f, 0.30f, 0, 0 },     { 0.18f, 0.08f, 0, 0 },        false, 0.15f, 0.03f,  700.f, 1.0f, BP, 0.20f, 0.f, 0.3f, -0.15f },
    { "NAGARA",    "KETTLEDRUM",      78.f,   1.5f, 0.04f, 1.40f, 1.00f, { 1.50f, 1.98f, 2.44f, 0 },     { 0.80f, 0.60f, 0.50f, 0 }, { 0.40f, 0.30f, 0.20f, 0 },    false, 0.40f, 0.12f, 1100.f, 1.0f, BP, 0.50f, 0.f, 0.5f,  0.00f },
    { "MRIDANGAM", "THOM",           110.f,   1.25f,0.03f, 0.50f, 0.95f, { 2.00f, 3.00f, 0, 0 },         { 0.30f, 0.20f, 0, 0 },     { 0.25f, 0.12f, 0, 0 },        false, 0.25f, 0.05f, 1200.f, 1.0f, BP, 0.45f, 0.f, 0.2f, -0.20f },
    { "DAYAN",     "TABLA NA",       330.f,   1.02f,0.01f, 0.90f, 0.70f, { 2.00f, 3.00f, 4.00f, 5.00f }, { 0.70f, 0.50f, 0.40f, 0.30f },{ 0.50f, 0.35f, 0.25f, 0.15f }, false, 0.20f, 0.015f,5000.f, 0.7f, HP, 0.60f, 0.f, 0.0f,  0.20f },
    { "DHOLAK",    "FOLK DRUM",      160.f,   1.4f, 0.03f, 0.45f, 0.90f, { 1.59f, 2.14f, 0, 0 },         { 0.25f, 0.18f, 0, 0 },     { 0.30f, 0.15f, 0, 0 },        false, 0.45f, 0.07f, 1800.f, 1.0f, BP, 0.50f, 0.f, 0.0f, -0.30f },
    { "KANJIRA",   "FRAME + JINGLE", 240.f,   1.3f, 0.02f, 0.25f, 0.60f, { 1.59f, 0, 0, 0 },             { 0.15f, 0, 0, 0 },         { 0.20f, 0, 0, 0 },            false, 0.90f, 0.28f, 6500.f, 0.8f, BP, 0.50f, 0.f, 0.0f,  0.30f },
    { "DAYAN TI",  "TABLA TI",       420.f,   1.05f,0.01f, 0.08f, 0.60f, { 2.00f, 3.00f, 0, 0 },         { 0.06f, 0.04f, 0, 0 },     { 0.30f, 0.15f, 0, 0 },        false, 0.30f, 0.02f, 4500.f, 0.7f, HP, 0.80f, 0.f, 0.0f,  0.25f },
    { "GHATAM",    "CLAY POT",       260.f,   1.15f,0.01f, 0.18f, 0.80f, { 1.72f, 2.90f, 0, 0 },         { 0.12f, 0.08f, 0, 0 },     { 0.30f, 0.15f, 0, 0 },        false, 0.30f, 0.03f, 2500.f, 1.2f, BP, 0.90f, 0.f, 0.0f, -0.25f },
    { "MANJIRA",   "HAND CYMBALS",  1800.f,   1.0f, 0.01f, 0.02f, 0.10f, { 1.00f, 1.47f, 2.09f, 2.76f }, { 2.40f, 1.80f, 1.40f, 1.00f },{ 0.35f, 0.30f, 0.22f, 0.15f }, true,  0.25f, 0.60f, 8000.f, 0.7f, HP, 0.60f, 0.f, 0.0f,  0.10f },
    { "GHUNGROO",  "ANKLE BELLS",   3200.f,   1.0f, 0.01f, 0.02f, 0.05f, { 1.00f, 1.33f, 1.71f, 0 },     { 0.35f, 0.30f, 0.25f, 0 }, { 0.20f, 0.15f, 0.12f, 0 },    true,  1.00f, 0.22f, 7500.f, 0.6f, HP, 0.40f, 0.f, 0.0f,  0.00f },
    { "SWELL",     "REVERSE RISE",   220.f,   1.0f, 0.01f, 0.0f,  0.00f, { 1.00f, 1.52f, 2.31f, 0 },     { 0.9f, 0.8f, 0.7f, 0 },    { 0.20f, 0.15f, 0.12f, 0 },    true,  1.00f, 0.25f,  300.f, 0.9f, BP, 0.00f, 2.f, 0.0f,  0.00f },
};

// ---------------------------------------------------------------------------
//  Mundos sonoros: reescriben el carácter de los 12 pads.
// ---------------------------------------------------------------------------
struct StyleDef
{
    const char* name;
    const char* tag;
    float tune;       // semitonos
    float decay;      // multiplicador de decays
    float body, noise, metal;
    float inharm;     // estira los modos metálicos
    float bright;     // multiplica la frecuencia del ruido
    float drive;      // saturación base del bus
    float roomSize, damping, roomMix;
    float sweep;      // multiplica la caída de pitch
    float subBase;    // capa sub base
    float gain;       // compensación de ganancia
    const PadDef* kit = nullptr;   // kit propio (nullptr = kit cinemático estándar)
};

inline constexpr StyleDef kStyles[] = {
    //  name        tag                     tune  decay body noise metal inh   bright drive room  damp  mix   sweep sub   gain
    { "EPICO",     "BLOCKBUSTER / HALL",    0.0f, 1.20f, 1.0f, 0.9f, 0.8f, 0.0f, 1.00f, 0.06f, 0.92f, 0.35f, 0.34f, 1.0f, 0.30f, 1.00f },
    { "HIBRIDO",   "TRAILER / SUB",        -2.0f, 0.90f, 1.1f, 1.1f, 1.0f, 0.1f, 1.30f, 0.55f, 0.85f, 0.50f, 0.22f, 1.6f, 0.70f, 0.85f },
    { "TRIBAL",    "PIEL / HUESO",          2.0f, 0.80f, 1.0f, 1.2f, 0.5f, 0.0f, 1.10f, 0.20f, 0.60f, 0.50f, 0.15f, 0.8f, 0.10f, 1.05f },
    { "ANDINO",    "BOMBO / CUECA",         3.0f, 0.70f, 0.9f, 1.3f, 0.3f, 0.0f, 0.80f, 0.10f, 0.70f, 0.60f, 0.18f, 0.7f, 0.00f, 1.10f },
    { "FUNDICION", "METAL / INDUSTRIAL",    0.0f, 1.00f, 0.8f, 1.0f, 1.8f, 0.6f, 1.40f, 0.45f, 0.80f, 0.20f, 0.25f, 1.2f, 0.30f, 0.85f },
    { "ABISMO",    "DARK / PROFUNDO",      -7.0f, 1.60f, 1.2f, 0.6f, 0.9f, 0.2f, 0.50f, 0.30f, 0.96f, 0.70f, 0.36f, 1.4f, 0.70f, 0.80f },
    { "PULSO",     "THRILLER / TICK",       5.0f, 0.45f, 0.9f, 0.9f, 0.7f, 0.1f, 1.50f, 0.25f, 0.50f, 0.30f, 0.12f, 2.0f, 0.40f, 1.05f },
    { "RITUAL",    "GONG / CAVERNA",       -3.0f, 1.50f, 0.9f, 0.8f, 1.3f, 0.3f, 0.90f, 0.10f, 0.95f, 0.55f, 0.48f, 0.9f, 0.20f, 0.95f },
    { "INDIA",     "TABLA / DHOL",          0.0f, 0.90f, 1.0f, 1.0f, 1.0f, 0.05f,1.10f, 0.10f, 0.82f, 0.45f, 0.26f, 1.0f, 0.15f, 1.05f, kIndiaPads },
};
constexpr int kNumStyles = (int) (sizeof (kStyles) / sizeof (kStyles[0]));

inline const PadDef& padDef (const StyleDef& st, int pad) { return st.kit != nullptr ? st.kit[pad] : kPads[pad]; }
inline const PadDef& padDef (int style, int pad) { return padDef (kStyles[style], pad); }

// ---------------------------------------------------------------------------
//  OSTINATO: patrones por capas de intensidad.
//  '.' nada · '1' '2' '3' golpe que aparece desde esa capa de INTENSIDAD
//  'a' 'b' 'c' lo mismo pero acentuado · 'g' ghost (capa 2) · 'h' ghost (capa 3)
//  'r' redoble de fusas (capa 3)
// ---------------------------------------------------------------------------
struct PatternRow { int pad; const char* steps; };
struct PatternDef
{
    const char* name;
    const char* tag;
    int length;          // pasos
    int stepsPerBeat;    // 4 = semicorcheas, 3 = tresillos (6/8)
    PatternRow rows[8];
    int numRows;
};

inline constexpr PatternDef kPatterns[] = {
    { "MARCHA DE GUERRA", "4/4  WAR MARCH", 16, 4, {
        { 2, "a..1..1.a..1..2." }, { 1, "a......2........" }, { 5, "....2.....2...2." }, { 4, ".......2.....2.2" },
        { 6, "..g.b..g..g.b.rr" }, { 7, "3.3.3.3.3.3.3.3." }, { 0, "c..............." }, { 8, "....3.......3..." } }, 8 },
    { "OSTINATO 6/8", "TRESILLOS", 12, 3, {
        { 2, "a.1a.1a.1a.1" }, { 3, "1.....2....." }, { 5, "..2..2..2..2" }, { 4, ".2..2..2..b." },
        { 6, "...b.....b.." }, { 7, "chhchhchhchh" }, { 0, "c..........." } }, 7 },
    { "PERSECUCION", "CHASE 16THS", 16, 4, {
        { 2, "a.1.a.1.a.1.a.11" }, { 4, "..2...2...2..2.2" }, { 5, "2...2...2...2..." }, { 6, "g.g.b.g.g.g.b.gr" },
        { 7, "hhchhhchhhchhhch" }, { 10, "....3.......3..." }, { 1, "a.......1......." } }, 7 },
    { "LATIDO", "HEARTBEAT", 16, 4, {
        { 1, "a..1....a..1...." }, { 3, "........2......." }, { 7, "3...3...3...3..." }, { 11, "........3......." },
        { 5, "......2.......2." } }, 5 },
    { "CUECA EPICA", "6/8 ANDINO", 12, 3, {
        { 3, "a..1..a.1.1." }, { 7, "1.11.11.11.1" }, { 2, "2.....2....." }, { 6, "...b.....b.." },
        { 4, ".2..2..2..2." }, { 0, "c..........." }, { 10, "...........3" } }, 7 },
    { "RITUAL", "TRIBAL LENTO", 16, 4, {
        { 3, "a.....1...a....." }, { 5, "...2.....2....2." }, { 4, "......2.......2." }, { 2, "a.......1......." },
        { 9, "3..............." }, { 7, "..h...h...h...h." }, { 8, "........3......." } }, 7 },
    { "TRAILER BUILD", "2 COMPASES", 32, 4, {
        { 2, "a.......1.......a...1...a.1.a1a1" }, { 1, "a...............a..............." },
        { 6, "........g.......g...g...b.b.brrr" }, { 5, "............2.......2...2.2.2222" },
        { 11, "........................3......." }, { 0, "c..............................." },
        { 10, "...............................c" } }, 7 },
    { "IMPACTOS", "HITS / SWELLS", 16, 4, {
        { 0, "a..............." }, { 1, "a..............." }, { 9, "2..............." }, { 8, "........3......." },
        { 11, "........2......." }, { 2, "a.........1.1..." } }, 6 },
    // --- India (con el kit INDIA: 1 = bayan, 4 = dayan, 7 = ti, 8 = ghatam, 9 = manjira, 10 = ghungroo)
    { "TEENTAAL", "16 MATRAS / TABLA", 16, 2, {
        { 1, "a11aa11aa....11a" }, { 4, "a111a111b111a111" }, { 7, "...g...g...g...g" }, { 9, "2...2.......2..." },
        { 8, "...3.3.....3.3.." }, { 10, "..h...h...h...h." }, { 0, "c..............." } }, 7 },
    { "BHANGRA", "DHOL CHAAL", 16, 4, {
        { 0, "a..a..a.a..a..a." }, { 5, "1.11.11.1.11.11." }, { 6, "....b.......b..." }, { 10, "g.g.g.g.g.g.g.g." },
        { 9, "3...3...3...3..." }, { 2, "c.......c......." } }, 6 },
};
constexpr int kNumPatterns = (int) (sizeof (kPatterns) / sizeof (kPatterns[0]));

// ---------------------------------------------------------------------------
//  Presets de fábrica (3 por mundo)
// ---------------------------------------------------------------------------
struct PresetDef
{
    const char* name;
    int style;
    float size, power, ensemble, distance, tension, tone;  // CORE
    float grit, sub, tail, width;                          // CHARACTER
    float hall, glue;                                      // FX
    int pattern;
    float intensity;
};

inline constexpr PresetDef kPresets[] = {
    //  name                      st  size  power ens   dist  tens  tone   grit  sub   tail  width  hall  glue  pat  int
    { "Titanes",                  0, 0.70f, 0.55f, 0.65f, 0.35f, 0.40f, 0.60f, 0.05f, 0.40f, 0.55f, 0.60f, 0.55f, 0.45f, 0, 0.70f },
    { "Marcha Final",             0, 0.60f, 0.60f, 0.50f, 0.25f, 0.35f, 0.65f, 0.05f, 0.30f, 0.45f, 0.55f, 0.45f, 0.50f, 0, 1.00f },
    { "Coliseo",                  0, 0.80f, 0.45f, 0.80f, 0.60f, 0.30f, 0.55f, 0.00f, 0.35f, 0.65f, 0.70f, 0.70f, 0.35f, 1, 0.60f },
    { "Trailer 2049",             1, 0.65f, 0.80f, 0.30f, 0.20f, 0.65f, 0.70f, 0.25f, 0.75f, 0.50f, 0.50f, 0.40f, 0.70f, 7, 1.00f },
    { "Impacto Neon",             1, 0.55f, 0.75f, 0.20f, 0.15f, 0.80f, 0.80f, 0.35f, 0.65f, 0.45f, 0.45f, 0.35f, 0.65f, 6, 0.80f },
    { "Cuenta Regresiva",         1, 0.50f, 0.70f, 0.35f, 0.30f, 0.55f, 0.65f, 0.20f, 0.55f, 0.40f, 0.50f, 0.40f, 0.60f, 2, 0.75f },
    { "Tambores del Fuego",       2, 0.50f, 0.55f, 0.75f, 0.20f, 0.30f, 0.60f, 0.10f, 0.15f, 0.40f, 0.65f, 0.30f, 0.40f, 5, 0.85f },
    { "Clan",                     2, 0.45f, 0.65f, 0.90f, 0.15f, 0.35f, 0.65f, 0.15f, 0.10f, 0.35f, 0.70f, 0.25f, 0.50f, 2, 0.70f },
    { "Piel y Hueso",             2, 0.40f, 0.50f, 0.45f, 0.10f, 0.25f, 0.70f, 0.20f, 0.05f, 0.30f, 0.50f, 0.20f, 0.35f, 1, 0.90f },
    { "Bombo Leguero",            3, 0.45f, 0.45f, 0.25f, 0.20f, 0.20f, 0.50f, 0.05f, 0.05f, 0.45f, 0.45f, 0.30f, 0.30f, 4, 0.55f },
    { "Cueca del Fin del Mundo",  3, 0.60f, 0.60f, 0.60f, 0.35f, 0.30f, 0.55f, 0.05f, 0.25f, 0.55f, 0.60f, 0.45f, 0.45f, 4, 1.00f },
    { "Altiplano",                3, 0.55f, 0.40f, 0.70f, 0.55f, 0.25f, 0.45f, 0.00f, 0.10f, 0.60f, 0.70f, 0.55f, 0.30f, 1, 0.65f },
    { "Fundicion",                4, 0.55f, 0.70f, 0.35f, 0.25f, 0.60f, 0.70f, 0.35f, 0.40f, 0.50f, 0.55f, 0.35f, 0.60f, 0, 0.85f },
    { "Yunque de Hierro",         4, 0.45f, 0.75f, 0.20f, 0.15f, 0.75f, 0.75f, 0.30f, 0.30f, 0.55f, 0.45f, 0.30f, 0.55f, 7, 0.70f },
    { "Astillero Valpo",          4, 0.65f, 0.60f, 0.55f, 0.45f, 0.50f, 0.60f, 0.25f, 0.50f, 0.65f, 0.65f, 0.50f, 0.50f, 2, 0.90f },
    { "Fosa de Atacama",          5, 0.85f, 0.55f, 0.40f, 0.55f, 0.55f, 0.40f, 0.10f, 0.80f, 0.70f, 0.60f, 0.60f, 0.45f, 3, 0.60f },
    { "Leviatan",                 5, 0.90f, 0.70f, 0.55f, 0.40f, 0.70f, 0.35f, 0.20f, 0.90f, 0.75f, 0.65f, 0.55f, 0.55f, 7, 0.90f },
    { "Presion",                  5, 0.75f, 0.50f, 0.30f, 0.65f, 0.45f, 0.45f, 0.15f, 0.70f, 0.60f, 0.55f, 0.65f, 0.40f, 5, 0.70f },
    { "Reloj",                    6, 0.35f, 0.55f, 0.10f, 0.15f, 0.55f, 0.75f, 0.15f, 0.45f, 0.30f, 0.45f, 0.25f, 0.55f, 3, 0.80f },
    { "Persecucion",              6, 0.45f, 0.70f, 0.25f, 0.20f, 0.65f, 0.75f, 0.20f, 0.55f, 0.35f, 0.55f, 0.25f, 0.65f, 2, 1.00f },
    { "Sala de Control",          6, 0.40f, 0.50f, 0.15f, 0.30f, 0.50f, 0.65f, 0.30f, 0.50f, 0.40f, 0.50f, 0.30f, 0.50f, 6, 0.70f },
    { "Gong del Cerro",           7, 0.70f, 0.40f, 0.50f, 0.50f, 0.35f, 0.50f, 0.00f, 0.30f, 0.75f, 0.70f, 0.65f, 0.30f, 5, 0.75f },
    { "Ceremonia",                7, 0.65f, 0.50f, 0.75f, 0.45f, 0.30f, 0.55f, 0.05f, 0.25f, 0.65f, 0.70f, 0.60f, 0.35f, 1, 0.80f },
    { "Eclipse",                  7, 0.80f, 0.55f, 0.40f, 0.65f, 0.55f, 0.45f, 0.10f, 0.55f, 0.80f, 0.75f, 0.75f, 0.40f, 7, 0.85f },
    { "Varanasi",                 8, 0.50f, 0.45f, 0.10f, 0.35f, 0.40f, 0.65f, 0.00f, 0.20f, 0.55f, 0.55f, 0.50f, 0.35f, 8, 0.70f },
    { "Bhangra Valpo",            8, 0.50f, 0.65f, 0.20f, 0.15f, 0.45f, 0.70f, 0.05f, 0.35f, 0.40f, 0.60f, 0.30f, 0.55f, 9, 1.00f },
    { "Templo de Shiva",          8, 0.75f, 0.55f, 0.45f, 0.55f, 0.50f, 0.55f, 0.05f, 0.50f, 0.70f, 0.70f, 0.65f, 0.45f, 5, 0.80f },
};
constexpr int kNumPresets = (int) (sizeof (kPresets) / sizeof (kPresets[0]));

// tier y velocidad de un carácter de patrón (tier 0 = nada)
struct StepInfo { int tier; float vel; bool roll; };
inline StepInfo decodeStep (char c)
{
    switch (c)
    {
        case '1': return { 1, 0.72f, false };
        case '2': return { 2, 0.70f, false };
        case '3': return { 3, 0.66f, false };
        case 'a': return { 1, 1.00f, false };
        case 'b': return { 2, 0.95f, false };
        case 'c': return { 3, 0.95f, false };
        case 'g': return { 2, 0.38f, false };
        case 'h': return { 3, 0.34f, false };
        case 'r': return { 3, 0.60f, true };
        default:  return { 0, 0.0f, false };
    }
}

inline const char* noteName (int midi)
{
    static const char* n[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    return n[((midi % 12) + 12) % 12];
}
} // namespace drumatics

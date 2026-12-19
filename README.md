# VALPODELICA · DRUMATICS — Cinematic & World Percussion v1.2

Un instrumento de percusión cinemática (VST3 / AU / Standalone) de **Valpodelica Music**.
Taikos, bombos legüeros, impactos de tráiler, booms sub, yunques, gongs y swells invertidos,
todo **100 % sintetizado** (sin samples): cuerpo con caída de pitch + modos resonantes + ruido
filtrado + click + capa sub. En el DAW aparece como *Valpodelica Music: Valpodelica Drumatics*
(fabricante `Vlpd`, plugin `Drmt`).

![DRUMATICS](docs/ui_drumatics.png)

## Concepto

Igual que ZENITH FM y CYMATICS: el diseño pesado vive dentro de **8 MUNDOS**. Eliges el mundo,
lo moldeas con 6 macros, le das carácter con 4 perillas + 2 de FX, y lo haces tocar solo con el **OSTINATO**.

### Los 12 pads (C1–B1, repetidos en C2–B2)

| Nota | Pad | Qué es |
|---|---|---|
| C1 | **IMPACTO** | golpe de tráiler: sub + ruido + metal inarmónico |
| C#1 | **BOOM** | sub drop largo |
| D1 | **TAIKO** | odaiko: parche grande con modos de membrana |
| D#1 | **BOMBO** | bombo legüero: cuero y madera |
| E1 / F1 | **TOM ALTO / BAJO** | floor toms paneados |
| F#1 | **CAJA** | caja de guerra |
| G1 | **MADERA** | baquetas / aro |
| G#1 | **YUNQUE** | anvil: modos metálicos que suenan largo |
| A1 | **GONG** | tam-tam con lavado de ruido |
| A#1 | **LATIGO** | latigazo / crack |
| B1 | **SWELL** | swell invertido de 2 tiempos, sincronizado al tempo: llega justo al golpe |

### Los 9 mundos

| Mundo | Carácter |
|---|---|
| **EPICO** | blockbuster orquestal, sala grande |
| **HIBRIDO** | tráiler moderno: sub, drive, barridos de pitch largos |
| **TRIBAL** | piel y hueso, seco, afinado arriba |
| **ANDINO** | bombo legüero y cueca: cuero, madera, sala chica |
| **FUNDICION** | industrial: metales estirados, brillo, saturación |
| **ABISMO** | oscuro y profundo: −7 st, colas largas, sub |
| **PULSO** | thriller: ticks cortos y tensos |
| **RITUAL** | gongs y caverna |
| **INDIA** | kit propio de percusión india (ver abajo) |

### Modo INDIA (kit propio)

Al elegir INDIA los 12 pads cambian de instrumento y conservan su rol en los patrones:

| Nota | Pad | Qué es |
|---|---|---|
| C1 | **DHOL** | golpe grave del dhol (dagga) |
| C#1 | **BAYAN** | tabla grave: el pitch **sube** tras el golpe (el "ghe") |
| D1 | **NAGARA** | timbal de templo |
| D#1 | **MRIDANGAM** | "thom", parche grave |
| E1 | **DAYAN** | tabla aguda "na": parciales armónicos afinados por el syahi |
| F1 | **DHOLAK** | tambor folclórico |
| F#1 | **KANJIRA** | pandero con sonaja |
| G1 | **DAYAN TI** | "ti" seco de la tabla |
| G#1 | **GHATAM** | olla de barro |
| A1 | **MANJIRA** | platillos de mano |
| A#1 | **GHUNGROO** | cascabeles de tobillo |
| B1 | **SWELL** | swell invertido (igual que el kit cinemático) |

## Controles

**CORE (MACROS)**
- **SIZE**: tamaño de los tambores (afinación + largo).
- **POWER**: transiente y saturación de bus.
- **ENSEMBLE**: de 1 a 8 músicos por golpe, con desfase humano, desafinación y paneo. Es el sonido "ejército de taikos".
- **DISTANCE**: cerca (seco, brillante) ↔ lejos (pre-delay, menos directo, más sala, más oscuro).
- **TENSION**: profundidad de la caída de pitch y tensión de los metales.
- **TONE**: brillo del kit.

**CHARACTER**: GRIT (bitcrush) · SUB (capa sinusoidal grave) · TAIL (largo de colas) · WIDTH (estéreo)

**FX RACK**: HALL (sala; tamaño y color según el mundo) · GLUE (compresor de bus)

**TUNE en cada pad** (v1.2): cada uno de los 12 pads tiene su propia perilla de afinación (±12 semitonos).
Arrastrar = semitonos enteros · **Ctrl/Cmd + arrastrar = fino (cents)** · doble clic = 0. Si el pad está afinado,
la cantidad aparece bajo la nota (por ejemplo +5 o −0.35). Tocar la perilla también selecciona el pad.

**PAD EDIT**: TUNE, DECAY, LEVEL y PAN del pad seleccionado (los 48 son automatizables; el TUNE se comporta igual que el de los pads).

**MASTER**: VOLUME + limitador a −0.5 dBFS · vúmetro · lectura de mundo, secuencia, capa y voces.

## OSTINATO

10 patrones que se tocan solos, sincronizados al DAW (o a su propio reloj si el DAW está detenido):

1. Marcha de Guerra · 2. Ostinato 6/8 · 3. Persecución · 4. Latido · 5. **Cueca Épica** (6/8 andino) ·
6. Ritual · 7. Tráiler Build (2 compases) · 8. Impactos · 9. **Teentaal** (16 matras, tabla) · 10. **Bhangra** (dhol chaal)

- **Mantén C3–A3** en el teclado y suena el patrón 1–10 mientras sostienes la tecla (la velocidad de la tecla manda).
- O usa **PLAY** para dejarlo en loop.
- **INTENSIDAD** abre capas: L1 base, L2 rellenos y ghosts, L3 todo (redobles, metales, impactos).
  El **mod wheel suma intensidad**: automatízalo y tienes un *build* cinematográfico.

**Extras**: logo de Valpodelica Music (70 px, con aire propio) que late con la salida, interfaz carbón con acento brasa,
**pads con onda de choque** (clic en el pad = golpe; más arriba = más fuerte), **sismógrafo**
que registra cada golpe en el papel, 27 presets (3 por mundo, también como programas del DAW),
botón **MUTATE**, 128 voces, doble clic en una perilla la devuelve a su valor por defecto.

## Compilar

Necesitas CMake ≥ 3.22 y un compilador C++17 (Visual Studio 2022 en Windows, Xcode en macOS).
JUCE 8.0.4 se descarga solo.

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

El resultado queda en `build/Drumatics_artefacts/Release/` (VST3, AU en Mac, Standalone).

**Sin compilar en tu máquina:** sube esta carpeta a un repositorio de GitHub. El workflow
`.github/workflows/build.yml` compila Windows, macOS (universal, firmado ad-hoc y validado con `auval`)
y Linux, y deja los plugins en *Actions → Artifacts*.

> En macOS, si un plugin descargado no abre: `xattr -cr` sobre el `.vst3` / `.component` y reescanear.

**Arnés de prueba** (recorrido del kit en los 9 mundos, demo cinemática y capturas de la UI):
```bash
cmake -B build -DDRUMATICS_BUILD_TESTS=ON && cmake --build build --config Release --target DrumaticsRender
./build/DrumaticsRender_artefacts/Release/DrumaticsRender ./renders
```

## Estructura

```
Assets/valpodelica_logo.png  logo Valpodelica Music
Source/Styles.h              kit cinemático + kit INDIA, 9 mundos, 10 patrones, 27 presets (edítalos aquí)
Source/Engine.h              DSP: voz de percusión, ensemble, glue, pre-delay
Source/PluginProcessor.*     parámetros, MIDI, OSTINATO, bus (tone, grit, drive, glue, hall, width, limitador)
Source/PluginEditor.*        interfaz (pads con onda de choque, sismógrafo, tira de pasos)
Tests/RenderTest.cpp         arnés de prueba
.github/workflows/build.yml  CI: build + firma ad-hoc + auval
```

## Ideas de uso

- **Build de tráiler**: preset *Trailer 2049*, mantén F#3 (patrón 7), sube el mod wheel de 0 a 100 % en 4 compases y remata con C1 + C#1.
- **Ejército de taikos**: mundo EPICO, ENSEMBLE ×8, DISTANCE 60 %, HALL 70 %.
- **Cueca del fin del mundo**: mundo ANDINO, patrón 5 (E3) y sube SIZE para que el bombo se vuelva gigante.
- **India**: preset *Varanasi* con el patrón Teentaal, o *Bhangra Valpo* para el groove del dhol; sube ENSEMBLE para una procesión.
- **Tensión de thriller**: PULSO + patrón *Latido*, TENSION alto, DISTANCE cerca.

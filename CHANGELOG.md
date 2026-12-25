# Changelog

## 0.1.0 — 2026-12-25
Primeira versão do **EPINOX ATMOS** (instrumento de atmosferas, "Feel the Invisible"). Build e instalador para Windows e Mac.

O que tem (tudo com efeito real no som):
- **4 camadas** independentes (A Foundation, B Texture, C Harmonics, D Movement) com liga/desliga, SOLO, MUTE, motor, volume, pan, oitava, semitom, fine, largura, filtro, envelope próprio (ENV TIME), FX SEND, KEY RANGE e VELOCITY RANGE.
- **Motor SYNTH**: Sine, Triangle, Saw, Square, Pulse, Super Saw (PolyBLEP), Harmonic Wave e Spectral Wave (tabelas aditivas sem harmônicos acima de Nyquist), Noise Wave; unison até 7, detune, analog drift, phase e random phase, HARMONIC AMOUNT.
- **COSMIC NOISE ENGINE** (motor NOISE de qualquer camada): White, Pink, Brown, Blue, Violet e 11 tipos processados (Cosmic Noise, Stellar Wind, Deep Space, Organic Air, Metallic Noise, Industrial Texture, Breathing Noise, Oceanic Texture, Electrical Atmos, Alien Noise, Analog Dust) com COLOR, DENSITY, MOVEMENT, RESONANCE, RANDOMNESS, TEXTURE e SPREAD.
- **7 modos do ATMOS ENGINE**: ATMOS, DARK ATMOS, ETHEREAL, DRONE, CINEMATIC, ORGANIC, EVOLVING. Cada um muda o processamento (camadas de intervalo e oitava, inclinação e presença, shimmer, respiração, sustentação contínua, crescimento, troca entre camadas, caráter do movimento e o mapa dos macros). Testado: os 21 pares de modos têm espectros diferentes.
- **Filtros** por camada e global: LP 12/24, HP 12/24, Band Pass, Notch, Ladder, Formant, Resonator. Gráfico com a resposta real (impulso medido).
- **ENV 1** (amplitude) e **ENV 2** (modulação): attack até 60 s, decay até 60 s, release até 120 s, curvas Linear/Exponential, LOOP no ENV 2, durações exatas.
- **LFO 1 e LFO 2**: 9 formas (inclui Slow Drift, Smooth Random, Sample & Hold), 0.001–30 Hz ou sincronizado (1/16 a 32 compassos), depth, phase, fade in, delay, smooth, retrigger, bipolar.
- **EVOLUTION ENGINE**: curva de até 16 pontos editável, TIME 0,1–300 s ou compassos, CURVE (Linear, Exponential, Logarithmic, S-Curve, Random Smooth, Custom com curvatura por trecho), AMOUNT, One Shot / Loop / Ping Pong / Random, Continuous / Per Note / Transport Sync.
- **INFINITE MOTION**: movimento independente por camada (afinação, filtro, pan, harmônicos, nível, largura) com velocidades diferentes, AMOUNT, SPEED, COMPLEXITY, RANDOM SEED (reproduzível), SYNC.
- **6 macros** (DEPTH, EVOLUTION, EMOTION, DENSITY, MOTION, SPACE), automatizáveis; 50% = neutro; o efeito de cada um depende do modo.
- **MODULATION MATRIX**: 8 roteamentos, 17 fontes (ENV, LFO, Evolution, Motion, Random Smooth, Velocity, Aftertouch, Mod Wheel, Key Tracking, 6 macros), 21 destinos, intensidade positiva e negativa, soma com limite.
- **FX**: DRIVE (Analog, Tube, Tape, Soft Clip, Harmonic Drive, com compensação de saída) → CHORUS → DELAY (Stereo, Ping Pong, Analog, Tape, Diffuse, Reverse; sync) → REVERB (Dark Space, Warm Hall, Cosmic Space, Cinematic, Shimmer, Infinite). Delay e reverb recebem o FX SEND de cada camada.
- **Estéreo**: largura M/S e graves em mono. **Saída**: volume, tune, proteção (nada passa de -0,2 dBFS), medidor, indicador de clip, correlação, contagem de vozes, CPU medida.
- **Vozes**: POLY, MONO, LEGATO, GLIDE, PITCH BEND, SUSTAIN PEDAL, VOICE LIMIT, roubo de voz sem estalo, **DRONE HOLD** com STOP e PANIC. Qualidade ECO (8 vozes, unison 3) / HIGH (12, 5) / ULTRA (16, 7).
- **A/B** com troca suave (~300 ms), Copy A to B / B to A.
- **58 presets** (Epinox Default, Nebula Atmos e 7 famílias de 8: Foundation, Dark, Ethereal, Drone, Cinematic, Organic, Evolving), nível padronizado em -20 dBFS (±2 dB). Presets do usuário (`.epxatmos`), favoritos, importar/exportar, anterior/próximo, categorias.
- **Interface** do mockup (1440 x 810, redimensionável), nebulosa reagindo ao som real e aos macros, qualidade visual OFF/LOW/HIGH, dicas em português, duplo clique volta ao padrão, valor editável, Ctrl/Cmd para ajuste fino.
- Testes: núcleo 397 verificações; validador do plugin 65 (som idêntico ao núcleo, estado, presets, A/B, 44,1–192 kHz, blocos de 1 a 2048, saída mono, interface sem controle sobreposto ou fora da janela). 0 falhas.

Ainda não existe (fica para as próximas fases): motores WAVETABLE, GRANULAR e SAMPLE, modo GRANULAR e família Granular, PARTICLE ENGINE, SPECTRAL MORPH, TENSION ENGINE, ATMOS GENERATOR, MIX FIT (ducking), TONALITY ENGINE, MIDI Learn, Undo/Redo de parâmetros, LFO por voz, busca de presets por texto, CLAP. Esses painéis não aparecem na interface.

Não testado: no Ableton e em outras DAWs, num Mac real, e a avaliação musical dos presets (feita só por medição de nível e espectro, sem audição).

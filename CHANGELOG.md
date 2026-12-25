# Changelog

## 1.0.0 — 2026-12-25
Versão completa do **EPINOX ATMOS**: tudo o que estava planejado para a v0.2, v0.3, v0.4 e v1.0, entregue de uma vez. Build e instalador para Windows e Mac.
Os presets e projetos da v0.1.0 continuam abrindo (IDs dos parâmetros não mudaram; os novos têm padrão neutro).

**Motores novos (v0.2)**
- **WAVETABLE**: 10 bancos próprios (Atmos, Dark, Cosmic, Organic, Metallic, Vocal, Cinematic, Ethereal, Evolving, Experimental; 16 quadros cada, sem aliasing), POSITION, WT DRIFT, STEREO (L e R em posições diferentes), HARMONIC, unison; **IMPORT WAV** cria uma tabela a partir do seu arquivo (quadros de 2048 amostras, até 64).
- **SAMPLE**: 8 sons próprios (Glass Bell, Soft Choir, Wind Breath, Metal Scrape, Plucked String, Singing Bowl, Vinyl Air, Deep Pad) ou **sua amostra** (WAV/AIFF/FLAC, botão LOAD ou arrastar e soltar no plugin); ROOT, PITCH TRACKING, START, END, LOOP com crossfade, REVERSE. O caminho do arquivo fica salvo no projeto.
- **GRANULAR**: grãos de 5 ms a 2 s tirados da fonte (própria ou sua), SIZE, DENSITY, POSITION, SCAN, PITCH, SPREAD, POS RAND, PITCH RND, REVERSE, envelope do grão (Hann, Tukey, Triangle, Decay), FREEZE. Grãos limitados pela qualidade (ECO 16 / HIGH 32 / ULTRA 64 por camada e voz).
- **PARTICLE ENGINE** (painel da direita): nuvem de grãos tirada do próprio som, 8 modos (Cosmic Dust, Nebula Cloud, Dark Particles, Frozen Matter, Harmonic Dust, Reverse Cloud, Organic Flow, Stellar Wind), GRAIN, SPREAD, MIX, DENSITY, PITCH, PITCH RND, POS RAND, REVERSE, FREEZE e FEEDBACK (limitado a 70%, com corte de graves).
- **Modo GRANULAR** no ATMOS ENGINE e família **Atmos Granular**.

**Processamento (v0.3)**
- **SPECTRAL MORPH** (painel da direita, com o espectro ao vivo): STFT de verdade (1024/2048/4096 conforme a qualidade). MORPH, TONE, EMPHASIS, BLUR, SMEAR, SHIFT (±24 semitons), DENSITY, FORMANT, ISOLATE (só harmônicos ou só ruído), FREEZE. Fica em paralelo com o som direto (MORPH = mistura), por isso a latência declarada continua 0; a parte espectral chega 21 a 85 ms depois do som direto, o que faz parte do efeito.
- **TENSION ENGINE**: 7 modos (Subtle, Dark, Rising, Cinematic, Harmonic Pressure, Suspended Atmosphere, Emotional), RISE de 1 a 32 compassos (segue a DAW tocando; parada, cresce enquanto a nota soa), TENSION, INTENSITY, DISSONANCE, DRIFT, RESOLUTION, MOVEMENT. Também é fonte e destino da matriz.
- **TONALITY ENGINE**: ROOT, SCALE (Chromatic, Major, Minor, Harmonic Minor, Dorian, Phrygian, Lydian, Pentatonic), INTERVALS (Octave, Fifth, Triad, Sus2, Sus4, Seventh, Ninth, dentro da escala), OCTAVES, DETUNE, ATONAL, KEY TRACK. Desligado, as notas não mudam.
- **ATMOS GENERATOR** (página GEN): 10 categorias, semente, VARIATION, COMPLEXITY, INTENSITY, respeitar a TONALITY, KEEP LAYERS / FX / PITCH, travas (macros, evolution, filtros, envelopes, movimento). Roda em segundo plano, ajusta o nível sozinho para -20 dBFS e o UNDO volta ao som anterior.

**Mixagem e fluxo de trabalho (v0.4)**
- **MIX FIT**: BACKGROUND, LOW CLEAN (20–500 Hz, 24 dB/oitava), PRESENCE, DISTANCE, AIR.
- **DUCKING**: por BPM (1/16 a 1 compasso), por **notas MIDI no canal 16** ou por **sidechain** (entrada auxiliar estéreo/mono); faixa Full, Lows ou Low-Mids; ATTACK e RELEASE; medidor da redução.
- **LFO por voz** (PER VOICE no LFO 1 e no LFO 2) e **LFO da camada** (forma, RATE, DEPTH e destino: Pitch, Cutoff, Level, Pan, Harmonic, WT Position, Grain Position).
- **MIDI Learn**: clique direito em qualquer knob → MIDI Learn → mexa no controle. Salvo no projeto; CLEAR MIDI LEARN na página VOICE.
- **UNDO / REDO** (60 passos; um arraste = um passo; automação da DAW não entra no histórico).
- **Busca de presets** por nome, família ou categoria (menu de presets → Buscar), e submenu por categoria.
- Matriz com 19 fontes (+ Particle Engine, Tension) e 28 destinos (+ Wavetable Position, Grain Size, Grain Density, Grain Position, Particle Mix, Spectral Morph, Tension Amount).

**Presets (v1.0)**
- **156 presets** (eram 58): as 9 famílias antigas + Granular, Wavetable, Sample, Spectral, Tension, Tonal, Melodic Techno, Progressive, Background, Noise e Pads. Todos medidos entre -20,8 e -19,8 dBFS (acorde de 4 notas).

**Interface**
- Abas dos 5 motores, 11 páginas no display (NEBULA, LAYER, MOD, MOTION, ADV, FX, TENSION, TONAL, MIX, GEN, VOICE), painéis PARTICLE ENGINE e SPECTRAL MORPH ativos, UNDO/REDO no rodapé, marca do CC ligado em cada knob, contador de grãos e de CCs na página VOICE.

**Correções**
- O parâmetro "Engine" de cada camada aceitava só SYNTH/NOISE; agora aceita os 5 motores (teste novo confere todas as listas de opções).
- SPECTRAL MORPH: o envelope do FORMANT podia chegar a zero ou ficar negativo e gerar silêncio/NaN no Mac (achado pelo teste do CI no preset Formant Shadows). Agora a soma é em double, a magnitude nunca fica negativa e o ganho do formant tem limite de +24 dB.

**Testes**: núcleo 901 verificações; validador do plugin 106 (inclui som da amostra do usuário igual ao núcleo, importação de tabela, estado com amostra/tabela/MIDI Learn, undo/redo, sidechain, gerador, busca e todas as páginas e motores sem controle sobreposto). 0 falhas. CPU: preset mais pesado 32% de um núcleo; estresse ULTRA 53%.

**Não testado**: no Ableton e em outras DAWs, num Mac e num Windows de verdade (só no CI), o sidechain dentro de uma DAW real (testado só com o host falso), o arrastar e soltar de arquivo, o MIDI Learn com controlador físico, e a avaliação musical dos 156 presets (feita por medição de nível, espectro e CPU, sem audição). CLAP não foi feito.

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

# EPINOX ATMOS — arquitetura (v1.2.0)

Resposta aos 28 itens da seção 37 do documento do projeto. Tudo o que está descrito existe no código da v1.2.0.

## 1. Arquitetura técnica
Duas camadas:
- **Núcleo** `include/atmos/` — C++20 puro, header-only, sem JUCE. Todo o som sai daqui (`atmos::Engine`). Testado sozinho (`tests/CoreTests.cpp`).
- **Plugin** `plugin/` — JUCE 8.0.12: parâmetros da DAW (APVTS), estado, presets, A/B e interface. O processador só copia os valores e o MIDI para o núcleo. O validador (`AtmosPluginCheck`) confere que o som do plugin é idêntico ao do núcleo, amostra por amostra.

## 2. Pastas e arquivos
| Arquivo | Conteúdo |
|---|---|
| `include/atmos/Params.h` | tabela única dos 447 parâmetros (ID, nome, faixa, padrão, unidade, opções) |
| `Dsp.h` | utilitários: aleatório determinístico, ruído de valor, suavizador, 1 polo, SVF, biquad, linha de atraso |
| `Osc.h` | osciladores do SYNTH (PolyBLEP, tabelas aditivas com mipmaps, Noise Wave) |
| `Noise.h` | COSMIC NOISE ENGINE (16 tipos) |
| `Filter.h` | FILTER ENGINE (9 tipos + Off) |
| `Mod.h` | ADSR, LFO, EVOLUTION ENGINE (curva + reprodução), INFINITE MOTION |
| `Modes.h` | perfis dos 8 modos do ATMOS ENGINE |
| `Fx.h` | Drive, Chorus, Delay, Reverb (FDN), Stereo, proteção de saída |
| `Fft.h` | FFT radix-2 própria (tabelas de onda e STFT) |
| `Wavetable.h` | tabelas de ondas com mipmaps (10 bancos + importação) |
| `Sample.h` | 8 fontes próprias + leitura com interpolação Hermite |
| `Granular.h` | SAMPLE player, motor GRANULAR por voz, PARTICLE ENGINE |
| `Spectral.h` | SPECTRAL MORPH (STFT, vocoder de fase) |
| `Generator.h` | ATMOS GENERATOR (regras por categoria + medição de nível) |
| `Engine.h` | vozes, camadas, matriz, macros, TENSION, TONALITY, MIX FIT, cadeia de saída, medidores |
| `Presets.h` | gerado por `tools/gen_presets.py` |
| `plugin/PluginProcessor.*` | APVTS, MIDI, transporte, estado, presets, A/B, CPU |
| `plugin/PluginEditor.*` | interface do mockup |
| `plugin/PluginCheck.cpp` | validador automático + imagens da interface |
| `tools/calibrate_levels.cpp` | mede o nível dos presets e grava `preset_levels.txt` |

## 3. Fluxo de processamento
MIDI (no ponto exato do bloco) → transporte (BPM, posição) → **passo de controle a cada 16 amostras** (no relógio absoluto: o resultado não depende do tamanho do bloco): macros + modo → LFO 1/2 → INFINITE MOTION → EVOLUTION → respiração/troca de camadas → matriz → parâmetros de cada voz e camada → **por amostra**: camadas A–D (SYNTH, NOISE, WAVETABLE, GRANULAR ou SAMPLE; altura pela TONALITY) → filtro da camada → envelope e LFO da camada → soma (principal e envio) → EQ do modo → filtro global → PARTICLE ENGINE → TENSION (riser + tremolo) → SPECTRAL MORPH (principal e envio) → DRIVE → CHORUS → DELAY (envio) → REVERB (envio + repetições do delay) → STEREO (M/S, graves em mono) → MIX FIT + DUCKING → volume → proteção → medidores.
Diferença do roteiro sugerido: delay e reverb usam o **envio** de cada camada (FX SEND).

## 4. Vozes
24 vozes físicas, até 16 soando (ECO 8, HIGH 12, ULTRA 16, e o VOICE LIMIT). Cada voz tem ENV 1, ENV 2, glide, evolução própria (Per Note) e as 4 camadas. Roubo de voz: prefere soltas e baixas; a voz roubada some em 4 ms. MONO/LEGATO usam pilha de notas (última tem prioridade, volta para a nota segurada). Sustain pedal, pitch bend (até ±24), CC 120/123. DRONE HOLD: soltar a tecla não para; um acorde novo (com todas as teclas soltas) substitui o anterior; STOP solta; PANIC corta em 4 ms e limpa as caudas.

## 5. Os modos do ATMOS ENGINE
Cada modo é um perfil (`Modes.h`) que o DSP usa de verdade: inclinação/presença/ar/corpo do EQ de saída, corte de graves, oscilador de intervalo dissonante, dobras de oitava, shimmer no reverb, respiração (AM lenta irregular), sustentação contínua (DRONE), crescimento lento (CINEMATIC), troca contínua A↔C e B↔D (EVOLVING), caráter do movimento (ORGANIC irregular), escala de ataque/release e de reverb, o que o EVOLUTION muda por padrão e o peso de cada macro. GRANULAR: mais densidade e aleatoriedade nos grãos e PARTICLE ENGINE mais presente.

## 6. Motores de síntese
SYNTH, NOISE, WAVETABLE (10 bancos + importação, morph estéreo), GRANULAR (fonte própria ou do usuário) e SAMPLE (WAV/AIFF/FLAC, pitch tracking, loop com crossfade, reverse).

## 7. Camadas
Cada camada tem os parâmetros `L::*` (`Params.h`) e gera por voz: unison (até 7) + parceiros do modo, ou ruído estéreo; filtro estéreo; envelope próprio (tempos do ENV 1 × ENV TIME); ganho com rampa de 16 amostras (sem estalo); pan de potência constante.

## 8. EVOLUTION ENGINE
Curva de até 16 pontos (editor gráfico), lida sem trava (buffer duplo). Fase anda pelo TIME (0,1–300 s ou 1–64 compassos). PLAY: One Shot, Loop, Ping Pong, Random. TRIGGER: Continuous (global), Per Note (uma evolução por voz), Transport Sync (posição da DAW). O valor (× AMOUNT, × macro EVOLUTION) é fonte da matriz e também move os destinos padrão do modo (corte, harmônicos, nível, ruído, largura, reverb, shimmer, dissonância, troca de camadas), centrado no meio da curva.

## 9–10. PARTICLE ENGINE e granular
Grãos pré-alocados (64 por camada e voz; a qualidade limita a 16/32/64; PARTICLE ×2), envelope Hann/Tukey/Triangle/Decay, posição/pitch/estéreo aleatórios com semente, freeze, probabilidade de reverse, normalização pela sobreposição. O PARTICLE ENGINE grava 4,5 s do som (anel) e tira os grãos dali; FEEDBACK ≤ 70% com corte em 120 Hz. Contador de grãos na interface.

## 11. Processamento espectral (SPECTRAL MORPH)
STFT N = 1024/2048/4096 (ECO/HIGH/ULTRA), hop N/4, janela Hann, fase sintetizada (vocoder de fase), normalização de energia por quadro. Tilt (TONE), ênfase de picos, blur no tempo, smear em frequência, shift, formant, density, isolação harmônico/ruído, freeze. Em paralelo com o som direto: latência declarada 0 (a parte espectral chega N amostras depois). Com SPECTRAL ALIGN (v1.1) o som direto também é atrasado N amostras (no mesmo anel da STFT, mesmo com o SPECTRAL desligado) e o plugin declara N ao host. Reconstrução sem efeito: SNR 88 dB.

## 12. COSMIC NOISE ENGINE
Gerador colorido (white, pink de Kellet, brown, blue, violet) + tipos processados que combinam filtros SVF modulados, ressonadores em pente inarmônicos, rajadas (sample & hold), estalos esparsos, respiração, ondas, modulação em anel. Controles reais: COLOR (inclinação), DENSITY, MOVEMENT, RESONANCE, RANDOMNESS, TEXTURE, SPREAD (descorrelação estéreo).

## 13. TENSION ENGINE
Ciclo de crescimento (RISE em compassos, seguindo o transporte quando a DAW toca) com resolução no fim. Cada modo tem sua assinatura: brilho, harmônicos, ruído de subida, intervalo dissonante (parceiro 3), microdesafinação e tremolo que acelera. Valor ao vivo na página TENSION; fonte e destino da matriz.

## 14. INFINITE MOTION
6 moduladores por camada (afinação, corte, pan, harmônicos, nível, largura) com razões irracionais entre si e entre camadas, cada um mistura de senoide lenta e ruído fbm (1–4 oitavas = COMPLEXITY). Semente determinística (RANDOM SEED, salva no preset). SYNC: tempo vindo do transporte da DAW.

## 15. ATMOS GENERATOR
Regras por categoria (10) sobre a tabela de parâmetros, com semente, variação a partir do som atual, travas por grupo, preservar camadas/efeitos/afinação, faixas seguras e medição de nível offline (6 s, alvo -20 dBFS, até 3 passes). Roda numa thread de fundo; a interface aplica o resultado e grava no UNDO.

## 16. MIX FIT
BACKGROUND, LOW CLEAN (HP 24 dB/oit.), PRESENCE (2,5 kHz), DISTANCE, AIR (10 kHz). DUCKING por BPM, por notas no canal MIDI 16 ou por sidechain (entrada auxiliar), em toda a faixa, só graves (< 200 Hz) ou graves e médios (< 800 Hz).

## 17. Os 6 macros
50% = neutro. Cada macro desloca vários destinos (veja `Engine::controlTick`), multiplicado pelo peso do modo:
DEPTH (corte mais escuro, mais graves e sub-oitava, camada A à frente, reverb maior, largura), EVOLUTION (escala do EVOLUTION e da matriz, troca de camadas), EMOTION (brilho, harmônicos, shimmer, tensão/dissonância, vibrato, ataque mais suave), DENSITY (unison extra, detune, ruído, camadas C/D, chorus), MOTION (INFINITE MOTION, LFOs, auto pan), SPACE (reverb mix e decay, delay, largura). Também são fontes da matriz.

## 18. MODULATION MATRIX
8 roteamentos (Source, Destination, Amount −100…+100%, liga/desliga, remover). Fontes por voz (ENV, velocity, key) e globais. Soma limitada a ±200% e escalada pelo macro EVOLUTION. Destinos globais (FX, largura, filtro global) usam as fontes da voz mais nova.

## 19. Visualizador central
Nebulosa calculada em baixa resolução (176×68 HIGH, 110×42 LOW, estática OFF) e ampliada, partículas e arco lunar. Lê só atômicos escritos pelo áudio (RMS, picos, bandas grave/aguda, nível de cada camada, evolution). Macros mudam profundidade, transformação, ondas, densidade, velocidade e expansão. Roda no timer da interface (30 Hz), nunca na thread de áudio.

## 20. Parâmetros e intervalos
A lista completa e única está em `include/atmos/Params.h` (447 parâmetros: 191 globais + 64 por camada). A DAW mostra todos com nome e unidade.

## 21. CPU
Taxa de controle de 16 amostras, coeficientes de filtro só no passo de controle, tabelas pré-calculadas, parceiros do modo só quando o nível > 0, FX desligado não processa. Medido (Linux, 1 núcleo, -O2): preset mais pesado com acorde de 4 notas ≈ 32%; estresse ULTRA 16 vozes × 4 camadas × unison 7 com todos os FX ≈ 53%. O plugin mostra a CPU medida na página VOICE.

## 22. Memória
Tudo reservado no `prepare()` (vozes, grãos, linhas de atraso, reverb, STFT, tabelas). Nenhum `new`/`vector` na thread de áudio; MIDI vai para um vetor com capacidade fixa. Amostras e tabelas do usuário são lidas na thread da interface e trocadas por ponteiro atômico; a antiga é liberada 2 s depois (nunca no áudio).

## 23. Latência
0 amostras por padrão. Com SPECTRAL ALIGN: 1024/2048/4096 amostras (ECO/HIGH/ULTRA), declaradas ao host (o processador confere a cada 250 ms e no prepareToPlay).

## 24. Dependências
JUCE 8.0.12 e clap-juce-extensions (commit fixo, MIT) baixados pelo CMake, CMake 3.22+, C++20. Instaladores: Inno Setup 6 (Windows), pkgbuild/productbuild (Mac). Nenhum serviço externo.

## 25. Plano incremental
- **0.1**: fases 1, 2, 3 + LFO/matriz/macros/FX/interface.
- **0.2**: WAVETABLE (com importação depois), SAMPLE (WAV/AIFF, drag and drop), GRANULAR + PARTICLE ENGINE, modo e família GRANULAR.
- **0.3**: SPECTRAL MORPH, TENSION ENGINE, TONALITY, ATMOS GENERATOR, CINEMATIC/EVOLVING ampliados.
- **0.4**: MIX FIT + DUCKING (BPM, MIDI, sidechain), LFO por voz, MIDI Learn, undo/redo, busca de presets.
- **1.0**: 0.2 + 0.3 + 0.4 entregues juntas e 156 presets.
- **1.2** (esta): 50 presets de techno (família Atmos Techno, 226 no total).
- **1.1**: MORPH A/B, MPE (bend/pressão/slide por nota; fontes Note Pressure e Slide), SPECTRAL ALIGN (latência declarada), REC (resample para GRANULAR/SAMPLE), WAVETABLE EDITOR, PRESET BROWSER (estrelas, tags, notas), RANDOM por seção (`randomizeSections` em `Generator.h`), arrastar ENV/LFO até um knob, tamanho da janela, CLAP (clap-juce-extensions fixo + `tools/clap_check.cpp`), instaladores com a marca EPINOX (`tools/make_installer_art.py`), 20 presets EPINOX Signature (176 no total). Falta: avaliação dos presets por audição.

## 26. Compilação
```
cmake -S . -B build && cmake --build build --config Release --target EpinoxAtmos_VST3 AtmosPluginCheck
# só o núcleo e os testes:
cmake -S . -B build-core -DATMOS_BUILD_PLUGIN=OFF && cmake --build build-core && ctest --test-dir build-core
```
O CI (GitHub Actions) gera `EPINOX-ATMOS-v<versão>-Windows-Setup.exe` (VST3 + CLAP) e `EPINOX-ATMOS-v<versão>-Mac.pkg` (VST3 + AU + CLAP, universal).

## 27. Testes
Núcleo: afinação (440 Hz, oct/semi/fine, tune, bend, 44,1–192 kHz), aliasing, formas de onda e ruídos distintos, envelopes exatos (60 s / 120 s), 4 camadas/solo/mute/ranges, polifonia/limite/roubo/mono/legato/glide/hold/stop/panic/pedal, mesmo som com qualquer bloco, 7 modos distintos, 6 macros, EVOLUTION (curvas, one shot, ping pong, transporte, por nota), MOTION reproduzível, matriz ±, delay/reverb estáveis com feedback máximo, drive com compensação, estéreo, todos os presets (nível, clip, NaN), drone de 3 minutos, estresse; v1.0: 10 bancos de tabela distintos, posição, sem aliasing, importação, sample (afinação 880 Hz, loop, reverse, start), granular (limites, densidade, determinismo, freeze), particle (28 pares de modos distintos, feedback estável, freeze), spectral (reconstrução 88 dB, bypass, shift, freeze, tone), tension (crescimento, transporte, suspensão), tonality (quantização, atonal, tríade), gerador (10 categorias, nível, determinismo, travas), mix fit e ducking (BPM, MIDI canal 16, sidechain, graves), LFO por voz e da camada.
Plugin: tipo instrumento, parâmetros = tabela, som = núcleo, taxas e blocos, saída mono, estado/curva/A/B no projeto, presets de fábrica e do usuário, favoritos, interface sem sobreposição em todas as páginas, renderizador por software no Windows, amostra do usuário = núcleo, tabela importada, estado com amostra/tabela/MIDI Learn, undo/redo, sidechain, gerador, busca, pluginval e auval (informativos).

## 28. Critérios de aceitação
Atendidos na v0.1: compila, é instrumento, recebe MIDI, estéreo, 4 camadas, modos com diferença real, EVOLUTION e INFINITE MOTION reais, COSMIC NOISE, 6 macros, automação, presets, estado, sem nota presa, feedback controlado, saída protegida, CPU medida e documentada.
Atendidos na v1.0: WAVETABLE/GRANULAR/SAMPLE, PARTICLE, SPECTRAL MORPH, TENSION, TONALITY, GENERATOR, MIX FIT/DUCKING, MIDI Learn, undo/redo, busca, 156 presets. Validação nas DAWs, no Mac real e por audição: só o Giliard pode fazer.

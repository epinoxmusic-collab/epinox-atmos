# EPINOX ATMOS

**Atmospheric Sound Engine — Feel the Invisible.** Instrumento virtual (VST3 / AU / CLAP) da EPINOX MUSIC para atmosferas, drones, pads, texturas e paisagens sonoras (Melodic Techno, Progressive, Organic/Deep House, Ambient, cinema).

Versão atual: **1.1.0** — veja o [CHANGELOG](CHANGELOG.md) e a [arquitetura](docs/ARQUITETURA.md). Visual alvo: `docs/mockup-atmos.png`.

## Instalar
- **Windows 10+**: `EPINOX-ATMOS-v1.1.0-Windows-Setup.exe` → `C:\Program Files\Common Files\VST3\EPINOX ATMOS.vst3` e (opcional) `C:\Program Files\Common Files\CLAP\EPINOX ATMOS.clap`
- **macOS 10.13+ (Intel) / 11+ (Apple Silicon)**: `EPINOX-ATMOS-v1.1.0-Mac.pkg` → `/Library/Audio/Plug-Ins/VST3`, `/Library/Audio/Plug-Ins/Components` e `/Library/Audio/Plug-Ins/CLAP`. Pacote sem notarização: se o macOS bloquear, botão direito → Abrir.
- No Ableton (10.1+): Preferências → Plug-ins → Rescan. Aparece em Plug-ins → VST3 (ou AU) → EPINOX MUSIC → EPINOX ATMOS (instrumento: arraste para uma faixa MIDI).

## Uso rápido
1. Escolha um modo no **ATMOS ENGINE** (ATMOS, DARK ATMOS, ETHEREAL, DRONE, GRANULAR, CINEMATIC, ORGANIC, EVOLVING) — ou gere uma atmosfera nova na página **GEN**.
2. Ligue as camadas no **LAYER ENGINE** (clique no nome para editar; arraste a barra para o volume) e escolha o motor nas abas SYNTH / NOISE / WAVETABLE / GRANULAR / SAMPLE. Arraste um WAV/AIFF para o plugin para usar a sua amostra.
3. Molde com os **6 macros** (50% = neutro).
4. Ligue o **EVOLUTION ENGINE** para a atmosfera se transformar sozinha; **INFINITE MOTION** mantém o som vivo em notas longas.
5. **PARTICLE ENGINE** e **SPECTRAL MORPH** (direita) transformam o som inteiro; **TENSION** e **TONAL** dão crescimento e tom; **MIX** encaixa na mixagem (LOW CLEAN, DUCKING por BPM, canal MIDI 16 ou sidechain).
6. **HOLD** sustenta o drone sem segurar a tecla; **STOP** solta; **PANIC** corta tudo.

Novidades da 1.1: MORPH A/B no rodapé, MPE (página VOICE), SPECTRAL ALIGN (ADV), REC (grava a atmosfera como amostra), WAVETABLE EDITOR (EDIT), PRESET BROWSER com estrelas/tags/notas (clique no nome do preset), RANDOM por seção (GEN), arrastar ENV/LFO até um knob, tamanho da janela e formato CLAP.

Atalhos: clique direito no knob = MIDI Learn / valor padrão; UNDO/REDO no rodapé; busca de presets no menu de presets; duplo clique no knob = valor padrão; duplo clique no valor = digitar; Ctrl/Cmd + arrastar = ajuste fino. Presets do usuário ficam em `EPINOX MUSIC/ATMOS/Presets` (pasta de dados do usuário).

## Compilar
```
cmake -S . -B build && cmake --build build --config Release --target EpinoxAtmos_VST3 AtmosPluginCheck
cmake -S . -B build-core -DATMOS_BUILD_PLUGIN=OFF && cmake --build build-core && ctest --test-dir build-core
```
GitHub Actions gera os artefatos `EPINOX-ATMOS-v<versão>-Windows` e `EPINOX-ATMOS-v<versão>-Mac`. Uma tag `vX.Y.Z` publica uma Release com os dois instaladores.

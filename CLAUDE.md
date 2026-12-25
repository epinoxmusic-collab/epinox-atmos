# EPINOX ATMOS — instruções do repositório
- Instrumento VST3/AU (`IS_SYNTH TRUE`, MIDI in, saída estéreo). Núcleo em `include/atmos/`: C++20 padrão, sem JUCE, sem alocação, sem trava e sem arquivo na thread de áudio. JUCE só em `plugin/`.
- O som do plugin tem de ser idêntico ao do núcleo (o `AtmosPluginCheck` compara amostra a amostra).
- Tabela única de parâmetros: `include/atmos/Params.h`. IDs são estáveis: nunca renomear nem reaproveitar um ID; parâmetro novo vai no fim do grupo e tem padrão neutro.
- Antes de commitar: `cmake -S . -B build-core -DATMOS_BUILD_PLUGIN=OFF && cmake --build build-core && ctest --test-dir build-core`.
  Com o plugin: rodar também o `AtmosPluginCheck` (Linux: `xvfb-run`).
- Presets: editar `tools/gen_presets.py` e rodar `python3 tools/gen_presets.py` (não editar `Presets.h` à mão). Nível: `tools/calibrate_levels.cpp` grava `tools/preset_levels.txt` (alvo -20 dBFS RMS com acorde de 4 notas).
- REGRA PERMANENTE: toda entrega tem build e instalador para Windows e Mac (CI) e o número da versão no CHANGELOG, no commit, no nome dos arquivos e no resumo. Versão em um lugar só: `project(... VERSION x.y.z)` no `CMakeLists.txt`.
- Destaque para a marca EPINOX (logo original, sem redesenhar) em toda a interface e nos instaladores.
- Não implementar botões sem função nem recursos fictícios. Painel do mockup que ainda não existe no DSP não aparece na interface.
- Windows: a janela é desenhada por software (`cmake/EpinoxSoftwareRenderer.cmake`). Não remover: o Direct2D derruba o Ableton com driver de vídeo antigo.
- Compatibilidade: Ableton Live 10.1+, Windows 10 1607+, macOS 10.13+ (Intel) / 11+ (Apple Silicon).
- ATMOS gera atmosferas (síntese, ruído, evolução). Não confundir com o VOID FX (efeito que transforma áudio) nem copiar o AURA LEAD.
- Decisões de produto são do dono (Giliard). Registrar mudanças no `CHANGELOG.md` e dizer sempre o que não foi testado.

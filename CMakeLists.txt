cmake_minimum_required(VERSION 3.22)

# macOS: binario universal. Parte Intel a partir do macOS 10.13 (Ableton Live 10.1+ em Macs antigos e via Rosetta);
# a parte Apple Silicon comeca no macOS 11 por definicao. Precisa vir antes de project().
if(APPLE)
  set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Arquiteturas do macOS" FORCE)
  set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "macOS minimo" FORCE)
endif()

project(EpinoxAtmos VERSION 1.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(MSVC)
  add_compile_options(/utf-8)
endif()

option(ATMOS_BUILD_PLUGIN "Compila o plugin (baixa o JUCE)" ON)
option(ATMOS_BUILD_CLAP "Compila tambem o formato CLAP (baixa o clap-juce-extensions)" ON)

# ---------------------------------------------------------------- nucleo DSP (sem JUCE) + testes
add_library(atmos_core INTERFACE)
target_include_directories(atmos_core INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)

enable_testing()
add_executable(AtmosCoreTests tests/CoreTests.cpp)
target_link_libraries(AtmosCoreTests PRIVATE atmos_core)
if(MSVC)
  target_compile_options(AtmosCoreTests PRIVATE /W4 /O2)
else()
  target_compile_options(AtmosCoreTests PRIVATE -Wall -Wextra -O2)
endif()
add_test(NAME AtmosCoreTests COMMAND AtmosCoreTests)

if(NOT ATMOS_BUILD_PLUGIN)
  return()
endif()

# ---------------------------------------------------------------- JUCE (versao fixa)
include(FetchContent)
FetchContent_Declare(JUCE
  GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
  GIT_TAG        8.0.12
  GIT_SHALLOW    TRUE)
FetchContent_MakeAvailable(JUCE)

# Janela por software no Windows (Direct2D derruba o Ableton com driver de video antigo)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/EpinoxSoftwareRenderer.cmake)
epinox_force_software_renderer(${juce_SOURCE_DIR})

# ---------------------------------------------------------------- plugin (instrumento)
if(APPLE)
  set(ATMOS_FORMATS VST3 AU Standalone)
else()
  set(ATMOS_FORMATS VST3 Standalone)
endif()

juce_add_plugin(EpinoxAtmos
  COMPANY_NAME "EPINOX MUSIC"
  COMPANY_WEBSITE "https://epinoxmusic.com"
  BUNDLE_ID com.epinoxmusic.atmos
  PLUGIN_MANUFACTURER_CODE Epnx
  PLUGIN_CODE EAtm
  PRODUCT_NAME "EPINOX ATMOS"
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE
  VST3_CATEGORIES Instrument Synth
  AU_MAIN_TYPE kAudioUnitType_MusicDevice
  FORMATS ${ATMOS_FORMATS})

set(ATMOS_PLUGIN_SOURCES
  plugin/PluginProcessor.cpp
  plugin/PluginEditor.cpp)
target_sources(EpinoxAtmos PRIVATE ${ATMOS_PLUGIN_SOURCES})
juce_add_binary_data(AtmosAssets SOURCES assets/epinox-logo.png)
target_include_directories(EpinoxAtmos PRIVATE plugin)
target_compile_definitions(EpinoxAtmos PUBLIC
  JUCE_WEB_BROWSER=0
  JUCE_USE_CURL=0
  JUCE_VST3_CAN_REPLACE_VST2=0
  JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(EpinoxAtmos
  PRIVATE atmos_core AtmosAssets juce::juce_audio_utils
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------- CLAP (clap-juce-extensions, licenca MIT, versao fixa)
if(ATMOS_BUILD_CLAP)
  FetchContent_Declare(clap_juce_extensions
    GIT_REPOSITORY https://github.com/free-audio/clap-juce-extensions.git
    GIT_TAG        b37119e4ddf7da3cc386370ae51831c6b37c0333
    GIT_SUBMODULES_RECURSE TRUE)
  FetchContent_MakeAvailable(clap_juce_extensions)
  clap_juce_extensions_plugin(TARGET EpinoxAtmos
    CLAP_ID "com.epinoxmusic.atmos"
    CLAP_FEATURES instrument synthesizer stereo ambient)
  # verificacao do CLAP: abre o .clap como uma DAW, toca um acorde e mede
  add_executable(AtmosClapCheck tools/clap_check.cpp)
  target_include_directories(AtmosClapCheck PRIVATE ${clap_juce_extensions_SOURCE_DIR}/clap-libs/clap/include)
  if(UNIX)
    target_link_libraries(AtmosClapCheck PRIVATE ${CMAKE_DL_LIBS})
  endif()
endif()

# ---------------------------------------------------------------- validacao do plugin (processador + interface, host falso)
juce_add_console_app(AtmosPluginCheck PRODUCT_NAME "AtmosPluginCheck")
target_sources(AtmosPluginCheck PRIVATE plugin/PluginCheck.cpp)
target_include_directories(AtmosPluginCheck PRIVATE plugin)
target_compile_definitions(AtmosPluginCheck PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(AtmosPluginCheck PRIVATE EpinoxAtmos atmos_core juce::juce_audio_utils juce::juce_recommended_config_flags)
# o validador cria muitos processadores na pilha do main; no Windows a pilha padrao (1 MB) estoura antes da 1a linha
if(MSVC)
  target_link_options(AtmosPluginCheck PRIVATE /STACK:16777216)
endif()

cmake_minimum_required(VERSION 3.22)

set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")
project(Reggaelux VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Windows: runtime de C++ estático, así el plugin abre en cualquier PC sin instalar "Visual C++ Redistributable"
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

add_subdirectory(JUCE)

# en Mac se instala solo; en Windows copiar a Program Files requiere admin, así que el .vst3 queda en build/
if (APPLE)
    set(RGLX_COPY TRUE)
else()
    set(RGLX_COPY FALSE)
endif()

juce_add_plugin(Reggaelux
    COMPANY_NAME "Perreo Labs"
    PLUGIN_MANUFACTURER_CODE Prlb
    PLUGIN_CODE Rglx
    FORMATS VST3 AU Standalone
    PRODUCT_NAME "Reggaelux"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD ${RGLX_COPY})

target_sources(Reggaelux PRIVATE
    Source/PluginProcessor.cpp
    Source/FactoryPresets.cpp
    Source/PluginEditor.cpp
    Source/ui/Look.cpp
    Source/ui/Widgets.cpp
    Source/ui/Pages.cpp
    Source/ui/WtEditor.cpp
    Source/ui/PresetBrowser.cpp)

# el código usa textos con acentos (UTF-8): MSVC necesita /utf-8 para no romperlos
if (MSVC)
    target_compile_options(Reggaelux PRIVATE /utf-8 /bigobj)
endif()

target_compile_definitions(Reggaelux PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(Reggaelux
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags)

# Herramienta de prueba: renderiza audio de cada preset y guarda una captura de la interfaz
juce_add_console_app(ReggaeluxSnap PRODUCT_NAME "ReggaeluxSnap")
target_sources(ReggaeluxSnap PRIVATE Tools/Snap.cpp)
target_link_libraries(ReggaeluxSnap PRIVATE Reggaelux)
target_include_directories(ReggaeluxSnap PRIVATE $<TARGET_PROPERTY:Reggaelux,INCLUDE_DIRECTORIES>)
target_compile_definitions(ReggaeluxSnap PRIVATE $<TARGET_PROPERTY:Reggaelux,COMPILE_DEFINITIONS>)

cmake_minimum_required(VERSION 3.22)

project(PerfectAutotune VERSION 1.0.0)

# ─── Disable VST2 backward compatibility ───────────────────────────────────
add_compile_definitions(JUCE_VST3_CAN_REPLACE_VST2=0)
set(JUCE_VST3_CAN_REPLACE_VST2 0)

# ─── MSVC: disable iterator debug overhead in Debug builds ─────────────────
if(MSVC)
    add_compile_definitions($<$<CONFIG:Debug>:_ITERATOR_DEBUG_LEVEL=0>)
endif()

# ─── JUCE (local clone) ────────────────────────────────────────────────────
# Uses the JUCE folder cloned alongside this project.
# Run from repo root: cmake -B build -G "Visual Studio 17 2022" -A x64
add_subdirectory(JUCE)

# ─── RubberBand (single-file build) ────────────────────────────────────────
# RubberBand uses Meson as primary build system. We use the single-file build
# instead, which bundles everything into one .cpp with no external dependencies.
add_library(rubberband STATIC rubberband/single/RubberBandSingle.cpp)
target_include_directories(rubberband PUBLIC rubberband)
# NOMINMAX prevents windows.h from defining min/max macros that clash with
# std::numeric_limits<T>::min() / max() used throughout RubberBand.
target_compile_definitions(rubberband PRIVATE NOMINMAX)

# ─── Plugin target ─────────────────────────────────────────────────────────
juce_add_plugin(PerfectAutotune
    COMPANY_NAME            "MonStudio"
    IS_SYNTH                FALSE
    NEEDS_MIDI_INPUT        FALSE
    NEEDS_MIDI_OUTPUT       FALSE
    IS_MIDI_EFFECT          FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE MnSt
    PLUGIN_CODE             PAtN
    FORMATS                 Standalone VST3
    PRODUCT_NAME            "PerfectAutotune"
)

# ─── Sources ───────────────────────────────────────────────────────────────
target_sources(PerfectAutotune
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
        Source/PitchDetector.cpp
        Source/PitchDetector.h
        Source/PitchCorrector.cpp
        Source/PitchCorrector.h
        Source/ScaleQuantizer.cpp
        Source/ScaleQuantizer.h
)

juce_generate_juce_header(PerfectAutotune)

# ─── Link libraries ────────────────────────────────────────────────────────
target_link_libraries(PerfectAutotune
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_dsp
        juce::juce_gui_extra
        rubberband
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

# ─── VST3 target extra definitions ─────────────────────────────────────────
if(TARGET PerfectAutotune_VST3)
    target_compile_definitions(PerfectAutotune_VST3
        PRIVATE
            JUCE_VST3_CAN_REPLACE_VST2=0
            JUCE_WEB_BROWSER=0
            JUCE_USE_CURL=0
    )
endif()

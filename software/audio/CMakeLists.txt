find_package(PkgConfig REQUIRED)
pkg_check_modules(FLUIDSYNTH REQUIRED IMPORTED_TARGET fluidsynth)
find_package(Threads REQUIRED)

add_library(harmonia_audio STATIC
    src/fluidsynth_engine.cpp
    src/synth_session.cpp
)

add_library(harmonia::audio ALIAS harmonia_audio)

target_include_directories(harmonia_audio
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(harmonia_audio
    PUBLIC
        harmonia::core
        PkgConfig::FLUIDSYNTH
        Threads::Threads
)

harmonia_set_warnings(harmonia_audio)

if(HARMONIA_ENABLE_SANITIZERS)
    harmonia_enable_sanitizers(harmonia_audio)
endif()
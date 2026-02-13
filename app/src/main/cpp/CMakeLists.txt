cmake_minimum_required(VERSION 3.22.1)
project(metronome_engine)

add_subdirectory(oboe)

add_library(
        metronome_engine
        SHARED
        native-lib.cpp
        AudioEngine.cpp
)

target_link_libraries(
        metronome_engine
        oboe
        android
        log
)

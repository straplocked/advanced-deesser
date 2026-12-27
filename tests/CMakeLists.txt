# Advanced De-Esser - offline DSP / processor tests (JUCE UnitTest based)
#
# Links against the plugin's shared-code static library so the tests exercise
# exactly the code that ships. Build with -DADVANCED_DEESSER_BUILD_TESTS=ON,
# run with `ctest --test-dir build` or `build/tests/AdvancedDeEsserTests`.

add_executable(AdvancedDeEsserTests
    TestMain.cpp
    ConformanceTests.cpp
    DeEsserTests.cpp
    SyntheticVoice.h
)

target_compile_features(AdvancedDeEsserTests PRIVATE cxx_std_20)

# Reuse the shared-code target's include paths and JUCE/plugin definitions
target_include_directories(AdvancedDeEsserTests PRIVATE
    $<TARGET_PROPERTY:AdvancedDeEsser,INCLUDE_DIRECTORIES>)
target_compile_definitions(AdvancedDeEsserTests PRIVATE
    $<TARGET_PROPERTY:AdvancedDeEsser,COMPILE_DEFINITIONS>)

target_link_libraries(AdvancedDeEsserTests PRIVATE AdvancedDeEsser pfs_test)

add_test(NAME AdvancedDeEsserTests COMMAND AdvancedDeEsserTests)

# Documentation screenshot host: opens the real editor in a window and runs the
# processor on a synthetic loop. Not a test; used by tools/capture_screenshots.sh.
add_executable(AdvancedDeEsserDocShotHost DocShotHost.cpp)
target_include_directories(AdvancedDeEsserDocShotHost PRIVATE
    $<TARGET_PROPERTY:AdvancedDeEsser,INCLUDE_DIRECTORIES>)
target_compile_definitions(AdvancedDeEsserDocShotHost PRIVATE
    $<TARGET_PROPERTY:AdvancedDeEsser,COMPILE_DEFINITIONS>)
target_link_libraries(AdvancedDeEsserDocShotHost PRIVATE AdvancedDeEsser)

# Runs a recording through the plugin and prints the gain reduction. Not a test.
add_executable(AdvancedDeEsserVoiceReport EXCLUDE_FROM_ALL VoiceReport.cpp)
target_include_directories(AdvancedDeEsserVoiceReport PRIVATE
    $<TARGET_PROPERTY:AdvancedDeEsser,INCLUDE_DIRECTORIES>)
target_compile_definitions(AdvancedDeEsserVoiceReport PRIVATE
    $<TARGET_PROPERTY:AdvancedDeEsser,COMPILE_DEFINITIONS>)
target_link_libraries(AdvancedDeEsserVoiceReport PRIVATE AdvancedDeEsser)

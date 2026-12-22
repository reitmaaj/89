cmake_minimum_required(VERSION 3.21)
project(cat89_openspiel LANGUAGES C CXX)
if(NOT DEFINED OPENSPIEL_SOURCE)
    message(FATAL_ERROR "Set OPENSPIEL_SOURCE to a prepared OpenSpiel checkout")
endif()
get_filename_component(OPENSPIEL_SOURCE "${OPENSPIEL_SOURCE}" ABSOLUTE)
get_filename_component(CAT89_ROOT "../.." ABSOLUTE BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
set(ENV{OPEN_SPIEL_BUILD_WITH_PYTHON} OFF)
set(ENV{OPEN_SPIEL_BUILD_WITH_LIBTORCH} OFF)
set(ENV{OPEN_SPIEL_BUILD_WITH_LIBNOP} OFF)
set(ENV{OPEN_SPIEL_BUILD_WITH_JULIA} OFF)
set(ENV{OPEN_SPIEL_BUILD_WITH_ORTOOLS} OFF)
set(ENV{OPEN_SPIEL_BUILD_WITH_ACPC} OFF)
set(ENV{OPEN_SPIEL_BUILD_WITH_HANABI} OFF)
set(ENV{OPEN_SPIEL_BUILD_WITH_XINXIN} OFF)
set(ENV{OPEN_SPIEL_BUILD_WITH_ROSHAMBO} OFF)
add_subdirectory("${OPENSPIEL_SOURCE}/open_spiel" openspiel EXCLUDE_FROM_ALL)
add_library(cat89_game STATIC
    "${CAT89_ROOT}/extensions/game/src/cat89_game.c"
    "${CAT89_ROOT}/extensions/game_search/src/cat89_game_search.c"
    "${CAT89_ROOT}/extensions/game_search_native/src/cat89_game_search_native.c")
target_include_directories(cat89_game PUBLIC "${CAT89_ROOT}/include")
set_target_properties(cat89_game PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF POSITION_INDEPENDENT_CODE ON)
target_compile_options(cat89_game PRIVATE -pedantic-errors -Wall -Wextra -Werror
    -Wconversion -Wsign-conversion -Wstrict-prototypes -Wmissing-prototypes)
add_library(cat89_game_openspiel SHARED src/cat89_game_search_openspiel.cpp)
target_compile_features(cat89_game_openspiel PRIVATE cxx_std_20)
target_include_directories(cat89_game_openspiel SYSTEM PRIVATE
    "${OPENSPIEL_SOURCE}"
    "${OPENSPIEL_SOURCE}/open_spiel/abseil-cpp"
    "${OPENSPIEL_SOURCE}/open_spiel/json/include")
target_link_libraries(cat89_game_openspiel PUBLIC cat89_game PRIVATE
    open_spiel::algorithms::minimax open_spiel::algorithms::mcts)
add_executable(cat89_test_game "${CAT89_ROOT}/test/unit/test_game.c")
set_target_properties(cat89_test_game PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
target_compile_definitions(cat89_test_game PRIVATE CAT89_TEST_OPENSPIEL)
target_compile_options(cat89_test_game PRIVATE -UNDEBUG -pedantic-errors -Wall -Wextra -Werror
    -Wconversion -Wsign-conversion -Wstrict-prototypes)
target_link_libraries(cat89_test_game PRIVATE cat89_game_openspiel)
enable_testing()
add_test(NAME cat89_game_openspiel COMMAND cat89_test_game)

add_executable(cat89_test_game_properties "${CAT89_ROOT}/test/unit/test_game_properties.c")
set_target_properties(cat89_test_game_properties PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
target_compile_definitions(cat89_test_game_properties PRIVATE CAT89_TEST_OPENSPIEL)
target_compile_options(cat89_test_game_properties PRIVATE -UNDEBUG -pedantic-errors -Wall -Wextra -Werror
    -Wconversion -Wsign-conversion -Wstrict-prototypes)
target_link_libraries(cat89_test_game_properties PRIVATE cat89_game_openspiel)
add_test(NAME cat89_game_openspiel_properties COMMAND cat89_test_game_properties)
add_dependencies(cat89_test_game cat89_test_game_properties)

cmake_minimum_required(VERSION 3.20)
project(stonewall VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(STONEWALL_ENABLE_ASAN "Enable AddressSanitizer (GCC/Clang)" OFF)
option(STONEWALL_ENABLE_UBSAN "Enable UndefinedBehaviorSanitizer (GCC/Clang)" OFF)

option(STONEWALL_ENABLE_IPO "Enable interprocedural optimisation for Release" OFF)
if(STONEWALL_ENABLE_IPO)
    include(CheckIPOSupported)
    check_ipo_supported(RESULT ipo_supported OUTPUT ipo_error LANGUAGES CXX)
    if(NOT ipo_supported)
        message(FATAL_ERROR "IPO unavailable: ${ipo_error}")
    endif()
    set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELEASE ON)
endif()

add_library(stonewall_options INTERFACE)
target_compile_features(stonewall_options INTERFACE cxx_std_23)
if(MSVC)
    target_compile_options(stonewall_options INTERFACE /W4 /permissive-)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(stonewall_options INTERFACE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

if(STONEWALL_ENABLE_ASAN OR STONEWALL_ENABLE_UBSAN)
    if(MSVC OR NOT CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        message(FATAL_ERROR "Sanitizer options require a GCC/Clang driver and sanitizer runtimes")
    endif()
    if(STONEWALL_ENABLE_ASAN)
        target_compile_options(stonewall_options INTERFACE -fsanitize=address)
        target_link_options(stonewall_options INTERFACE -fsanitize=address)
    endif()
    if(STONEWALL_ENABLE_UBSAN)
        target_compile_options(stonewall_options INTERFACE -fsanitize=undefined -fno-sanitize-recover=undefined)
        target_link_options(stonewall_options INTERFACE -fsanitize=undefined -fno-sanitize-recover=undefined)
    endif()
    target_compile_options(stonewall_options INTERFACE -fno-omit-frame-pointer)
endif()

add_library(stonewall_position STATIC
    src/position/attack_generation.cpp
    src/position/chess_move.cpp
    src/position/fen_decoder.cpp)
target_link_libraries(stonewall_position PUBLIC stonewall_options)
target_include_directories(stonewall_position PUBLIC src)

add_library(stonewall_rules STATIC
    src/rules/dead_position.cpp
    src/rules/game_history.cpp
    src/rules/move_generation.cpp
    src/rules/move_play.cpp)
target_link_libraries(stonewall_rules PUBLIC stonewall_position)

add_library(stonewall_tools STATIC src/tools/perft.cpp)
target_link_libraries(stonewall_tools PUBLIC stonewall_rules)

add_library(stonewall_evaluation STATIC src/evaluation/pesto.cpp)
target_link_libraries(stonewall_evaluation PUBLIC stonewall_position)

add_library(stonewall_search STATIC EXCLUDE_FROM_ALL
    src/search/move_ordering.cpp
    src/search/search.cpp)
target_link_libraries(stonewall_search PUBLIC stonewall_rules PRIVATE stonewall_evaluation)

add_executable(stonewall src/app/engine_main.cpp src/app/uci.cpp)
target_link_libraries(stonewall PRIVATE stonewall_search stonewall_tools)
target_compile_definitions(stonewall PRIVATE STONEWALL_VERSION="${PROJECT_VERSION}")

add_executable(stonewall_analysis EXCLUDE_FROM_ALL src/app/board_analysis.cpp)
target_link_libraries(stonewall_analysis PRIVATE stonewall_search)

include(CTest)
if(BUILD_TESTING)
    function(add_stonewall_test module name)
        add_executable(${name}_test tests/${module}/${name}_test.cpp)
        target_link_libraries(${name}_test PRIVATE stonewall_${module})
        add_test(NAME ${name} COMMAND ${name}_test)
        set_tests_properties(${name} PROPERTIES TIMEOUT 30)
    endfunction()

    add_stonewall_test(position square)
    add_stonewall_test(position position)
    add_stonewall_test(position fen)
    add_stonewall_test(position attacks)
    add_stonewall_test(position move)
    add_stonewall_test(rules game_history)
    add_stonewall_test(rules move_generation)
    add_stonewall_test(rules make_move)
    add_stonewall_test(rules legal_moves)
    add_stonewall_test(tools perft)
    add_stonewall_test(evaluation pesto)
    add_stonewall_test(search move_ordering)
    add_stonewall_test(search search)
    find_package(Threads REQUIRED)
    target_link_libraries(search_test PRIVATE stonewall_evaluation Threads::Threads)
    # Depth five makes and undoes nearly five million moves, even under ASan.
    set_tests_properties(perft PROPERTIES TIMEOUT 120)
    add_test(NAME board COMMAND ${CMAKE_COMMAND}
        -DPROGRAM=$<TARGET_FILE:stonewall> -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/app/board.cmake)
    set_tests_properties(board PROPERTIES TIMEOUT 30)
endif()

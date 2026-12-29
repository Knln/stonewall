execute_process(COMMAND "${PROGRAM}" --board
    RESULT_VARIABLE status OUTPUT_VARIABLE board ERROR_VARIABLE errors)
set(expected [[
8 r n b q k b n r
7 p p p p p p p p
6 . . . . . . . .
5 . . . . . . . .
4 . . . . . . . .
3 . . . . . . . .
2 P P P P P P P P
1 R N B Q K B N R
  a b c d e f g h
]])
if(NOT status STREQUAL "0" OR NOT errors STREQUAL "" OR NOT board STREQUAL expected)
    message(FATAL_ERROR "Unexpected --board result (${status})\n${errors}${board}")
endif()

execute_process(COMMAND "${PROGRAM}" --help
    RESULT_VARIABLE status OUTPUT_VARIABLE help ERROR_VARIABLE errors)
if(NOT status STREQUAL "0" OR NOT errors STREQUAL "" OR
   NOT help MATCHES "--board" OR NOT help MATCHES "C[+][+]23")
    message(FATAL_ERROR "Missing board help (${status})\n${errors}${help}")
endif()

# Undo Black's reply and play a different one from the same position.
execute_process(COMMAND "${PROGRAM}" --board e2e4 e7e5 undo c7c5
    RESULT_VARIABLE status OUTPUT_VARIABLE board ERROR_VARIABLE errors)
set(expected [[
8 r n b q k b n r
7 p p . p p p p p
6 . . . . . . . .
5 . . p . . . . .
4 . . . . P . . .
3 . . . . . . . .
2 P P P P . P P P
1 R N B Q K B N R
  a b c d e f g h
]])
if(NOT status STREQUAL "0" OR NOT errors STREQUAL "" OR NOT board STREQUAL expected)
    message(FATAL_ERROR "Unexpected board after undo (${status})\n${errors}${board}")
endif()

foreach(invalid IN ITEMS e2e5 undo)
    execute_process(COMMAND "${PROGRAM}" --board ${invalid}
        RESULT_VARIABLE status OUTPUT_VARIABLE board ERROR_VARIABLE errors)
    if(NOT status STREQUAL "2" OR NOT board STREQUAL "" OR NOT errors MATCHES "${invalid}")
        message(FATAL_ERROR "Expected rejection of ${invalid} (${status})\n${errors}${board}")
    endif()
endforeach()

function(expect_moves expected)
    execute_process(COMMAND "${PROGRAM}" --moves ${ARGN}
        RESULT_VARIABLE status OUTPUT_VARIABLE output ERROR_VARIABLE errors
        OUTPUT_STRIP_TRAILING_WHITESPACE)
    string(REPLACE "\n" ";" moves "${output}")
    list(SORT moves)
    if(NOT status STREQUAL "0" OR NOT errors STREQUAL "" OR NOT moves STREQUAL expected)
        message(FATAL_ERROR "Unexpected --moves ${ARGN} (${status})\n${errors}${output}")
    endif()
endfunction()

set(opening_moves a2a3 a2a4 b1a3 b1c3 b2b3 b2b4 c2c3 c2c4 d2d3 d2d4
                  e2e3 e2e4 f2f3 f2f4 g1f3 g1h3 g2g3 g2g4 h2h3 h2h4)
expect_moves("${opening_moves}")

set(black_replies a7a5 a7a6 b7b5 b7b6 b8a6 b8c6 c7c5 c7c6 d7d5 d7d6
                  e7e5 e7e6 f7f5 f7f6 g7g5 g7g6 g8f6 g8h6 h7h5 h7h6)
expect_moves("${black_replies}" e2e4 e7e5 undo)

execute_process(COMMAND "${PROGRAM}" --divide 3
    RESULT_VARIABLE status OUTPUT_VARIABLE output ERROR_VARIABLE errors
    OUTPUT_STRIP_TRAILING_WHITESPACE)
string(REPLACE "\n" ";" branches "${output}")
list(SORT branches)
set(expected "Nodes: 8902" "a2a3 380" "a2a4 420" "b1a3 400" "b1c3 440"
    "b2b3 420" "b2b4 421" "c2c3 420" "c2c4 441" "d2d3 539" "d2d4 560"
    "e2e3 599" "e2e4 600" "f2f3 380" "f2f4 401" "g1f3 440" "g1h3 400"
    "g2g3 420" "g2g4 421" "h2h3 380" "h2h4 420")
if(NOT status STREQUAL "0" OR NOT errors STREQUAL "" OR NOT branches STREQUAL expected)
    message(FATAL_ERROR "Unexpected divide result (${status})\n${errors}${output}")
endif()

execute_process(COMMAND "${PROGRAM}" --perft 2 e2e4
    RESULT_VARIABLE status OUTPUT_VARIABLE output OUTPUT_STRIP_TRAILING_WHITESPACE)
if(NOT status STREQUAL "0" OR NOT output STREQUAL "Nodes: 600")
    message(FATAL_ERROR "Unexpected e2e4 branch: ${output}")
endif()

execute_process(COMMAND "${PROGRAM}" --perft 3 --fen "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1"
    RESULT_VARIABLE status OUTPUT_VARIABLE output OUTPUT_STRIP_TRAILING_WHITESPACE)
if(NOT status STREQUAL "0" OR NOT output STREQUAL "Nodes: 2812")
    message(FATAL_ERROR "Unexpected rook endgame count: ${output}")
endif()

foreach(args IN ITEMS "--perft" "--perft;-1" "--divide;2x" "--perft;14"
                      "--perft;2;--fen" "--divide;1;e2e5")
    execute_process(COMMAND "${PROGRAM}" ${args}
        RESULT_VARIABLE status OUTPUT_VARIABLE output ERROR_VARIABLE errors)
    if(NOT status STREQUAL "2" OR NOT output STREQUAL "" OR errors STREQUAL "")
        message(FATAL_ERROR "Expected rejection of ${args} (${status})")
    endif()
endforeach()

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

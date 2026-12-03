# Fails if a static library refers to the heap, exception or RTTI runtime.
# Usage: cmake -DNM=<nm> -DLIBRARY=<file> -P CheckNoHeap.cmake
execute_process(
    COMMAND ${NM} --undefined-only --demangle ${LIBRARY}
    OUTPUT_VARIABLE symbols
    RESULT_VARIABLE result)
if(NOT result EQUAL 0)
    message(FATAL_ERROR "nm failed on ${LIBRARY}")
endif()

set(forbidden
    "operator new" "operator delete" " malloc" " calloc" " realloc" " free"
    "__cxa_allocate_exception" "__cxa_throw" "__dynamic_cast" "typeinfo for")
foreach(symbol IN LISTS forbidden)
    string(FIND "${symbols}" "${symbol}" position)
    if(NOT position EQUAL -1)
        message(FATAL_ERROR "${LIBRARY} refers to '${symbol}'. Production code must not use the heap, exceptions or RTTI.")
    endif()
endforeach()
message(STATUS "${LIBRARY}: no heap, exception or RTTI references")

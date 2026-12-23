find_program(MINGW_GCC
    NAMES x86_64-w64-mingw32-gcc
)

if(NOT MINGW_GCC)
    message(FATAL_ERROR "Not found x86_64-w64-mingw32-gcc")
endif()

execute_process(
    COMMAND "${MINGW_GCC}" -print-file-name=libgcc.a
    OUTPUT_VARIABLE _libgcc_path
    OUTPUT_STRIP_TRAILING_WHITESPACE
    RESULT_VARIABLE _result
)

if(NOT "${_result}" STREQUAL "0" OR NOT EXISTS "${_libgcc_path}")
    message(FATAL_ERROR "Failed to find libgcc.a at ${MINGW_GCC}")
endif()

get_filename_component(MINGW_GCC_DIR "${_libgcc_path}" DIRECTORY)
message(STATUS "Directory MinGW GCC: ${MINGW_GCC_DIR}")


execute_process(
    COMMAND "${MINGW_GCC}" -print-file-name=libwinpthread.dll.a
    OUTPUT_VARIABLE _libwinpthread_path
    OUTPUT_STRIP_TRAILING_WHITESPACE
    RESULT_VARIABLE _result
)

if(NOT "${_result}" STREQUAL "0" OR NOT EXISTS "${_libwinpthread_path}")
    message(FATAL_ERROR "Failed to find libwinpthread.dll.a at ${MINGW_GCC}")
endif()

get_filename_component(MINGW_GCC_DIR2 "${_libwinpthread_path}" DIRECTORY)
message(STATUS "Directory MinGW GCC2: ${MINGW_GCC_DIR2}")

set(MINGW_BUILD_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../build/mingw64/bin")
message(STATUS "Build OPolyglot dll directory: ${MINGW_BUILD_DIR}")
set(DEST_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../bin")
message(STATUS "Destination directory:${DEST_DIR}")



set(_dlls)


function(create_list_dll_dependencies exe_or_dll)
	find_program(OBJDUMP_EXECUTABLE
        NAMES x86_64-w64-mingw32-objdump
        REQUIRED
    )
    execute_process(
        COMMAND "${OBJDUMP_EXECUTABLE}" "-p" "${DEST_DIR}/${exe_or_dll}"
        RESULT_VARIABLE _result
        OUTPUT_VARIABLE _dump_output
        ERROR_VARIABLE _dump_error
    )

    if(NOT "${_result}" STREQUAL "0")
        message(FATAL_ERROR "objdump finished with an error: ${_dump_error}")
	else()
		#message(STATUS "${_dump_output}")
    endif()

    string(REPLACE "\r\n" "\n" _dump_output "${_dump_output}")
    string(REPLACE "\n" ";" _dump_lines "${_dump_output}")

	set(_new_dlls)

    foreach(_line IN LISTS _dump_lines)
        if(_line MATCHES "DLL( Name)?:[ \t]*([^ \t]+)")
			list(FIND _dlls "${CMAKE_MATCH_2}" index)
			if(index EQUAL -1)
				list(APPEND _dlls "${CMAKE_MATCH_2}")
				unset(_dll_path CACHE)
				unset(_dll_path)
				find_file(_dll_path
						NAME	"${CMAKE_MATCH_2}"
						PATHS	"${MINGW_BUILD_DIR}" "${MINGW_GCC_DIR}" "${MINGW_GCC_DIR2}"
						NO_DEFAULT_PATH
						)
				if(_dll_path)
					file(COPY "${_dll_path}" DESTINATION "${DEST_DIR}")
					list(APPEND _new_dlls "${CMAKE_MATCH_2}")
					message("Copy ${CMAKE_MATCH_2} is ${_dll_path}")
				else()
					message(WARNING "Not found DLL: ${CMAKE_MATCH_2}")
				endif()
			endif()
        endif()
    endforeach()
	if(_new_dlls)
		foreach(_dll IN LISTS _new_dlls)
			create_list_dll_dependencies("${_dll}")	
		endforeach()
	endif()
endfunction()
create_list_dll_dependencies("opolyglot.exe")

find_program(MINGW_STRIP NAMES x86_64-w64-mingw32-strip)

if(NOT MINGW_STRIP)
    message(FATAL_ERROR "Not found: x86_64-w64-mingw32-strip")
endif()

execute_process(
            COMMAND "${MINGW_STRIP}" "--strip-debug" "${CMAKE_CURRENT_SOURCE_DIR}/../bin/opolyglot.exe"
            RESULT_VARIABLE result
        	)
if(NOT result EQUAL 0)
	message(FATAL_ERROR "strip failed: ${CMAKE_CURRENT_SOURCE_DIR}/../bin/opolyglot.exe")
endif()


file(GLOB dll_files LIST_DIRECTORIES false "${CMAKE_CURRENT_SOURCE_DIR}/../bin/*.dll")

if(NOT dll_files)
    message(WARNING "No DLL found in '${CMAKE_CURRENT_SOURCE_DIR}/../bin' for stripping")
else()
    foreach(dll IN LISTS dll_files)
        message(STATUS "Stripping: ${dll}")

        execute_process(
            COMMAND "${MINGW_STRIP}" "--strip-debug" "${dll}"
            RESULT_VARIABLE result
        )
		if(NOT result EQUAL 0)
            message(FATAL_ERROR "strip failed: ${dll}")
        endif()
		
    endforeach()
endif()

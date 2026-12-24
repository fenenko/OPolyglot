cmake_minimum_required(VERSION 3.20.6)
project(OPolyglot LANGUAGES CXX)



option(ASAN	"AddressSanitizer on Linux" OFF)
option(SNAP "Building the snap package" OFF)
option(FLATPAK "Building the flatpak package" OFF)
option(APPIMAGE "Building the AppImage" OFF)
option(BUILD_DEPS "Building dependencies" OFF)
option(BUILD_FOR_WINDOWS "Cross-compiling a Windows application from Linux" OFF)
option(ENABLE_UPDATE_LOCALES "Update locale files" OFF)
#Configuring available locales within the program
set(LOCALES
    en es fr cs uk sr de it pl ru tr pt nl da ro fi sv no
    bg el az sq id hu sk hr sl lt lv et is vi
)

set(WX_EXPECTED_VERSION "3.4.0")

set(ZLIB_VERSION		"v1.3.2")
set(PCRE2_VERSION		"pcre2-10.50")
set(JPEGTURBO_VERSION	"3.2.2")
set(JBIGKIT_VERSION		"v2.2")
set(WXWIDGETS_VERSION	"v3.4.0")
set(TESSERACT_VERSION	"5.5.5")
set(LIBTIFF_VERSION		"v4.7.2")
set(LIBPNG_VERSION		"v1.6.59")
set(OPENSSL_VERSION		"openssl-3.6.5")
set(LIBPSL_VERSION		"0.23.3")
set(CURL_VERSION		"curl-8_24_0")
set(LEPTONICA_VERSION	"1.87.0")
set(OPENBLAS_VERSION	"v0.3.34")
set(BERGAMOT_VERSION	"69c16b73f5e907466799d79e14b8df2241479c41")
set(PDFIUM_URL_MINGW	"https://github.com/bblanchon/pdfium-binaries/releases/download/chromium%2F8230/pdfium-win-x64.tgz")
set(PDFIUM_SHA256_MINGW	"87e9e231c61305fb571cd18e2fa19f9d95a2f3604bd2214a82153da9bfaebdfa")
set(PDFIUM_URL_LINUX	"https://github.com/bblanchon/pdfium-binaries/releases/download/chromium%2F8230/pdfium-linux-x64.tgz")
set(PDFIUM_SHA256_LINUX "c6574db9540041abed514ec5ab51a764a281b9c36bee764b81397ac39ead63a8")
set(LINUX_DEPLOY_URL	"https://github.com/linuxdeploy/linuxdeploy/releases/download/1-alpha-20251107-1/linuxdeploy-x86_64.AppImage")
set(LINUX_DEPLOY_GTK_URL	"https://raw.githubusercontent.com/linuxdeploy/linuxdeploy-plugin-gtk/master/linuxdeploy-plugin-gtk.sh")

message(STATUS "---------------------------------------------------------------------------------------------------")
message(STATUS "---------------------------------------------------------------------------------------------------")
message(STATUS "---------------------------------------------------------------------------------------------------")
message(STATUS "-----------HELP------------------------")
message(STATUS "Configuration for simple Linux build")
message(STATUS "\tcmake -S . -B build")
message(STATUS "Configuration with AddressSanitizer support in Linux")
message(STATUS "\tcmake -S . -B build -DASAN=ON")
message(STATUS "Configuration for building a snap package in Linux")
message(STATUS "\tcmake -S . -B build -DSNAP=ON")
message(STATUS "Configuration for building a flatpak package in Linux")
message(STATUS "\tcmake -S . -B build -DFLATPAK=ON")
message(STATUS "Configuration for building an AppImage on Linux")
message(STATUS "\tcmake -S . -B build -DAPPIMAGE=ON")
message(STATUS "Configuration for cross-compiling for Windows in Linux")
message(STATUS "\tcmake -S . -B build -DBUILD_FOR_WINDOWS=ON")
message(STATUS "Configuration for building dependencies")
message(STATUS "\tcmake -S . -B build -DBUILD_DEPS=ON (or) cmake -S . -B build -DBUILD_DEPS=ON -DBUILD_FOR_WINDOWS=ON")
message(STATUS "Building dependencies")
message(STATUS "\tcmake --build build --target build_deps")
message(STATUS "Building the project")
message(STATUS "\tcmake --build build --target opolyglot")
message(STATUS "Update locale files")
message(STATUS "\tcmake --build build --target update_locales")
message(STATUS "Configure LD_LIBRARY_PATH")
message(STATUS "\texport LD_LIBRARY_PATH=$(readlink -f ./bin):$LD_LIBRARY_PATH")
message(STATUS "---------------------------------------------------------------------------------------------------")
message(STATUS "---------------------------------------------------------------------------------------------------")
message(STATUS "---------------------------------------------------------------------------------------------------")

#Checking installed options.
if(BUILD_FOR_WINDOWS)
	if(ASAN)
	message(FATAL_ERROR "An error occurred: Both \"BUILD_FOR_WINDOWS\" and \"ASAN\" were enabled simultaneously")
	endif()
	if(SNAP)
	message(FATAL_ERROR "An error occurred: Both \"BUILD_FOR_WINDOWS\" and \"SNAP\" were enabled simultaneously")
	endif()
	if(FLATPAK)
	message(FATAL_ERROR "An error occurred: Both \"BUILD_FOR_WINDOWS\" and \"FLATPAK\" were enabled simultaneously")
	endif()
	if(APPIMAGE)
	message(FATAL_ERROR "An error occurred: Both \"BUILD_FOR_WINDOWS\" and \"APPIMAGE\" were enabled simultaneously")
	endif()
endif()
if(ASAN)
	if(SNAP)
	message(FATAL_ERROR "An error occurred: Both \"ASAN\" and \"SNAP\" were enabled simultaneously")
	endif()
	if(FLATPAK)
	message(FATAL_ERROR "An error occurred: Both \"ASAN\" and \"FLATPAK\" were enabled simultaneously")
	endif()
	if(APPIMAGE)
	message(FATAL_ERROR "An error occurred: Both \"ASAN\" and \"APPIMAGE\" were enabled simultaneously")
	endif()
endif()
if(SNAP)
	if(FLATPAK)
	message(FATAL_ERROR "An error occurred: Both \"SNAP\" and \"FLATPAK\" were enabled simultaneously")
	endif()
	if(APPIMAGE)
	message(FATAL_ERROR "An error occurred: Both \"SNAP\" and \"APPIMAGE\" were enabled simultaneously")
	endif()
endif()
if(FLATPAK)
	if(APPIMAGE)
	message(FATAL_ERROR "An error occurred: Both \"FLATPAK\" and \"APPIMAGE\" were enabled simultaneously")
	endif()
endif()

#Configuration pkg-config
if(BUILD_FOR_WINDOWS)
	set(PC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/build/mingw64/lib/pkgconfig")
	set(NEW_PREFIX "${CMAKE_CURRENT_SOURCE_DIR}/build/mingw64")
	set(PKG_CONFIG_USE_CMAKE_PREFIX_PATH FALSE)

	set(PKG_CONFIG_EXECUTABLE
    	"/usr/bin/x86_64-w64-mingw32-pkg-config"
	    CACHE FILEPATH "MinGW pkg-config executable"
	)

	set(ENV{PKG_CONFIG_PATH} "")
	set(ENV{PKG_CONFIG_LIBDIR}
    	"${CMAKE_CURRENT_SOURCE_DIR}/build/mingw64/lib/pkgconfig"
	)
elseif(NOT SNAP AND NOT FLATPAK)
	set(PC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/build/linux/lib/pkgconfig")
	set(NEW_PREFIX "${CMAKE_CURRENT_SOURCE_DIR}/build/linux")
	set(PKG_CONFIG_USE_CMAKE_PREFIX_PATH FALSE)
	

	set(_my_pc_path
    	"${CMAKE_CURRENT_SOURCE_DIR}/build/linux/lib/pkgconfig"
	)

	if(DEFINED ENV{PKG_CONFIG_PATH} AND NOT "$ENV{PKG_CONFIG_PATH}" STREQUAL "")
    	string(APPEND _my_pc_path ":$ENV{PKG_CONFIG_PATH}")
	endif()

	set(ENV{PKG_CONFIG_PATH} "${_my_pc_path}")
	unset(ENV{PKG_CONFIG_LIBDIR})
endif()
if(NOT BUILD_DEPS)
message(STATUS "-----------CONFIGURATION BUILD FOR OPOLYGLOT------------------------")
if(BUILD_FOR_WINDOWS)
	if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/build/mingw64/bin/wx-config")
		set(WX_CONFIG_EXECUTABLE "${CMAKE_CURRENT_SOURCE_DIR}/build/mingw64/bin/wx-config")
		set(WX_CONFIG_PREFIX "--prefix=${CMAKE_CURRENT_SOURCE_DIR}/build/mingw64")
	else()
		message(FATAL_ERROR "wxWidgets is not installed, please use the: \"cmake -S . -B build -DBUILD_DEPS=ON -DBUILD_FOR_WINDOWS=ON && cmake --build build --target build_deps\"")
	endif()
else()
	if(SNAP OR FLATPAK)
		find_program(WX_CONFIG_EXECUTABLE NAMES wx-config REQUIRED)
		set(WX_CONFIG_PREFIX)
	else()
		if(EXISTS "build/linux/bin/wx-config")
			set(WX_CONFIG_EXECUTABLE "${CMAKE_CURRENT_SOURCE_DIR}/build/linux/bin/wx-config")
			set(WX_CONFIG_PREFIX	"--prefix=${CMAKE_CURRENT_SOURCE_DIR}/build/linux")
		else()
			message(FATAL_ERROR "wxWidgets is not installed, please use the: \"cmake -S . -B build -DBUILD_DEPS=ON && cmake --build build --target build_deps\"")
		endif()
	endif()
endif()
execute_process(
    COMMAND "${WX_CONFIG_EXECUTABLE}" --version
    OUTPUT_VARIABLE WX_VERSION
    RESULT_VARIABLE WX_CONFIG_RESULT
    OUTPUT_STRIP_TRAILING_WHITESPACE
)

if(NOT "${WX_CONFIG_RESULT}" STREQUAL "0")
    message(FATAL_ERROR "Failed to run wx-config")
endif()

if(NOT "${WX_VERSION}" STREQUAL "${WX_EXPECTED_VERSION}")
    message(FATAL_ERROR
        "wxWidgets 3.4.0 is required, found: ${WX_VERSION} See details in CMakeLists.txt")
endif()

message(STATUS "wxWidgets has been found ${WX_VERSION}")

#rebuilding .pc files
if(PC_DIR)
	message(STATUS "rebuilding .pc files")
	file(TO_CMAKE_PATH "${NEW_PREFIX}" NEW_PREFIX)

	file(GLOB_RECURSE pc_files LIST_DIRECTORIES false "${PC_DIR}/*.pc")

	if(NOT pc_files)
    	message(WARNING "No '.pc' files found in directory '${PC_DIR}'")
	endif()

	foreach(pc_file IN LISTS pc_files)
    file(STRINGS "${pc_file}" lines)
    set(new_content "")
    set(found_prefix FALSE)

    foreach(line IN LISTS lines)
        if(line MATCHES "^[ \t]*prefix[ \t]*=")
            set(found_prefix TRUE)
            set(line "prefix=${NEW_PREFIX}")
        endif()

        string(APPEND new_content "${line}\n")
    endforeach()

    if(found_prefix)
        file(READ "${pc_file}" old_content)

        if(NOT old_content STREQUAL new_content)
            file(WRITE "${pc_file}.bak" "${old_content}")
            file(WRITE "${pc_file}" "${new_content}")
            message(STATUS "Prefix updated in: ${pc_file} (backup created as: ${pc_file}.bak)")
        else()
            message(STATUS "Prefix already matches the given prefix in: ${pc_file}")
        endif()
    else()
        message(WARNING "No 'prefix=' line found in file '${pc_file}', no changes made")
    endif()
	endforeach()
endif()

find_package(PkgConfig REQUIRED)

#generation <Version.h>
execute_process(
		COMMAND git describe --tags --always
		WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
		OUTPUT_VARIABLE APP_VERSION
		RESULT_VARIABLE GIT_RESULT
		OUTPUT_STRIP_TRAILING_WHITESPACE
		)

if(NOT GIT_RESULT STREQUAL "0")
	message(FATAL_ERROR "Failed to get version from git")
endif()

configure_file(
    "${CMAKE_SOURCE_DIR}/src/Version.h.in"
    "${CMAKE_BINARY_DIR}/generated/Version.h"
    @ONLY
)

	message(STATUS "OPolyglot version:\t${APP_VERSION}")

    find_program(XGETTEXT_EXECUTABLE NAMES xgettext REQUIRED)
    find_program(MSGMERGE_EXECUTABLE NAMES msgmerge REQUIRED)


	file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/cmake")


	configure_file(
			"${CMAKE_CURRENT_SOURCE_DIR}/cmake/update_translations.cmake.in"
			"${CMAKE_BINARY_DIR}/cmake/update_translations.cmake"
			@ONLY
			)

	add_custom_target(update_locales
			COMMAND "${CMAKE_COMMAND}"
			"-DXGETTEXT_EXECUTABLE=${XGETTEXT_EXECUTABLE}"
			"-DMSGMERGE_EXECUTABLE=${MSGMERGE_EXECUTABLE}"
			"-DGIT_VERSION=${GIT_VERSION}"
			"-DSOURCE_DIR=${CMAKE_SOURCE_DIR}"
			-P "${CMAKE_CURRENT_BINARY_DIR}/cmake/update_translations.cmake"
			VERBATIM
			)


if(NOT SNAP)
	find_program(MSGFMT_EXECUTABLE NAMES msgfmt REQUIRED)

	set(MO_FILES)

	foreach(LOCALE IN LISTS LOCALES)
    	set(PO_FILE
        	"${CMAKE_CURRENT_SOURCE_DIR}/src/locale/${LOCALE}/opolyglot.po")
	    set(MO_DIR
    	    "${CMAKE_CURRENT_SOURCE_DIR}/bin/locale/${LOCALE}")
	    set(MO_FILE
    	    "${MO_DIR}/opolyglot.mo")

	    add_custom_command(
    	    OUTPUT "${MO_FILE}"
        	COMMAND "${CMAKE_COMMAND}" -E make_directory "${MO_DIR}"
	        COMMAND "${MSGFMT_EXECUTABLE}"
    	        -v -c
        	    -o "${MO_FILE}"
            	"${PO_FILE}"
	        DEPENDS "${PO_FILE}"
    	    COMMENT "Compiling ${LOCALE} translation"
        	VERBATIM
	    )

    	list(APPEND MO_FILES "${MO_FILE}")
	endforeach()

	add_custom_target(compile-po DEPENDS ${MO_FILES})
endif()


set(OPOLYGLOT_SOURCES
		src/MainOPolyglot.cpp
		src/GuiOPolyglot.cpp
		src/OPolyglot.cpp
		src/OPolyglotDownload.cpp
		src/OPolyglotSettings.cpp
		src/Utils.cpp
		src/OPolyglotFullscreenFrame.cpp
		src/OPolyglotEvent.cpp
		src/OPolyglotTaskBar.cpp
		src/OPolyglotProcessingRules.cpp
		src/OPolyglotAbout.cpp
		src/LibOPolyglot.cpp
		src/OPolyglotDebug.cpp
		src/OPolyglotEditTranslating.cpp
		src/OPolyglotDialogError.cpp
   		)

add_executable(opolyglot ${OPOLYGLOT_SOURCES})

	file(MAKE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/bin")
	file(MAKE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/bin/res")
if(BUILD_FOR_WINDOWS)
	configure_file(
	    "${CMAKE_CURRENT_SOURCE_DIR}/scripts/setup.iss.in"
	    "${CMAKE_CURRENT_SOURCE_DIR}/bin/setup.iss"
    	@ONLY
	)	
#build resource
	find_program(WINDRES_EXECUTABLE
    	NAMES x86_64-w64-mingw32-windres
	    REQUIRED
	)

	set(RESOURCE_RC "${CMAKE_CURRENT_SOURCE_DIR}/src/resource.rc")
	set(RESOURCE_RES "${CMAKE_CURRENT_BINARY_DIR}/obj/resource.res")
	set(WX_INCLUDE_DIR "${CMAKE_BINARY_DIR}/mingw64/include/wx-3.4")

	file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/obj")

	add_custom_command(
    	OUTPUT "${RESOURCE_RES}"
	    COMMAND "${WINDRES_EXECUTABLE}"
    	    "-I${WX_INCLUDE_DIR}"
        	"${RESOURCE_RC}"
	        -O coff
    	    -o "${RESOURCE_RES}"
	    DEPENDS "${RESOURCE_RC}"
    	VERBATIM
	)

	target_sources(opolyglot PRIVATE "${RESOURCE_RES}")

#copy using dll and strip 
	message(STATUS "Start find and copy dll dependencies")
	add_custom_command(TARGET opolyglot POST_BUILD
			COMMAND "${CMAKE_COMMAND}"
				-P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/copy_dll_dependencies.cmake"
			#copy resources
			COMMAND "${CMAKE_COMMAND}" -E copy_if_different
				"${CMAKE_CURRENT_SOURCE_DIR}/README.md"
				"${CMAKE_CURRENT_SOURCE_DIR}/bin"
			COMMAND "${CMAKE_COMMAND}" -E copy_if_different
				"${CMAKE_CURRENT_SOURCE_DIR}/res/cacert.pem"
				"${CMAKE_CURRENT_SOURCE_DIR}/bin"
			COMMAND "${CMAKE_COMMAND}" -E copy_if_different
				"${CMAKE_CURRENT_SOURCE_DIR}/doc/LICENSES.mingw64.txt"
				"${CMAKE_CURRENT_SOURCE_DIR}/bin"
			COMMAND "${CMAKE_COMMAND}" -E copy_if_different
				"${CMAKE_CURRENT_SOURCE_DIR}/res/download.xml"
				"${CMAKE_CURRENT_SOURCE_DIR}/bin/res"
			VERBATIM
			)
elseif(APPIMAGE)
	set(LINUXDEPLOY_PATH
			"${CMAKE_BINARY_DIR}/tools/linuxdeploy-x86_64.AppImage"
			)
	set(LINUXDEPLOY_GTK_PATH
			"${CMAKE_BINARY_DIR}/tools/linuxdeploy-plugin-gtk.sh"
			)
	file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/tools")
	if(NOT EXISTS "${LINUXDEPLOY_PATH}")
    	file(DOWNLOAD
        	"${LINUX_DEPLOY_URL}"
	        "${LINUXDEPLOY_PATH}"
    	    SHOW_PROGRESS
        	TLS_VERIFY ON
	        STATUS _download_status
    		)

	    list(GET _download_status 0 _status_code)
    	list(GET _download_status 1 _status_message)

	    if(NOT _status_code EQUAL 0)
    	    file(REMOVE "${LINUXDEPLOY_PATH}")
        	message(FATAL_ERROR "Failed to load linuxdeploy: ${_status_message}")
	    endif()
	endif()

	file(CHMOD "${LINUXDEPLOY_PATH}"
    	PERMISSIONS
        	OWNER_READ OWNER_WRITE OWNER_EXECUTE
	        GROUP_READ GROUP_EXECUTE
    	    WORLD_READ WORLD_EXECUTE
		)
	if(NOT EXISTS "${LINUXDEPLOY_GTK_PATH}")
    	file(DOWNLOAD
        	"${LINUX_DEPLOY_GTK_URL}"
	        "${LINUXDEPLOY_GTK_PATH}"
    	    SHOW_PROGRESS
        	TLS_VERIFY ON
	        STATUS _download_status
    		)

	    list(GET _download_status 0 _status_code)
    	list(GET _download_status 1 _status_message)

	    if(NOT _status_code EQUAL 0)
    	    file(REMOVE "${LINUXDEPLOY_GTK_PATH}")
        	message(FATAL_ERROR "Failed to load linuxdeploy-gtk: ${_status_message}")
	    endif()
	endif()
	file(CHMOD "${LINUXDEPLOY_GTK_PATH}"
    	PERMISSIONS
        	OWNER_READ OWNER_WRITE OWNER_EXECUTE
	        GROUP_READ GROUP_EXECUTE
    	    WORLD_READ WORLD_EXECUTE
		)
	file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/AppDir")
	file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/AppDir/res")
	file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/AppDir/usr/lib")
	file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/AppDir/usr/share/applications")
	file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/AppDir/locale")
	add_custom_command(TARGET opolyglot POST_BUILD
			COMMAND "${CMAKE_COMMAND}" -E echo
				"copy resources"
			COMMAND "${CMAKE_COMMAND}" -E copy_directory
				"${CMAKE_CURRENT_SOURCE_DIR}/bin/locale"
				"${CMAKE_BINARY_DIR}/AppDir/locale"
			COMMAND "${CMAKE_COMMAND}" -E copy_if_different
				"${CMAKE_CURRENT_SOURCE_DIR}/doc/LICENSES.snap.txt"
				"${CMAKE_BINARY_DIR}/AppDir/LICENSES.txt"
			COMMAND "${CMAKE_COMMAND}" -E copy_if_different
				"${CMAKE_CURRENT_SOURCE_DIR}/README.md"
				"${CMAKE_BINARY_DIR}/AppDir"
			COMMAND "${CMAKE_COMMAND}" -E copy_if_different
				"${CMAKE_CURRENT_SOURCE_DIR}/res/cacert.pem"
				"${CMAKE_BINARY_DIR}/AppDir"
			COMMAND "${CMAKE_COMMAND}" -E copy_if_different
				"${CMAKE_CURRENT_SOURCE_DIR}/res/download.xml"
				"${CMAKE_BINARY_DIR}/AppDir/res"
			COMMAND "${CMAKE_COMMAND}" -E echo
				"run linuxdeploy..."
			COMMAND "${CMAKE_COMMAND}" -E env
		        "APPIMAGE_EXTRACT_AND_RUN=1"
				"LD_LIBRARY_PATH=${CMAKE_CURRENT_SOURCE_DIR}/build/linux/lib:$ENV{LD_LIBRARY_PATH}"
        		"PATH=${CMAKE_BINARY_DIR}/tools:$ENV{PATH}"
		        "${LINUXDEPLOY_PATH}"
        		--appdir "${CMAKE_BINARY_DIR}/AppDir"
		        --executable "$<TARGET_FILE:opolyglot>"
		        --desktop-file "${CMAKE_CURRENT_SOURCE_DIR}/appimage/opolyglot.desktop"
        		--icon-file "${CMAKE_CURRENT_SOURCE_DIR}/appimage/opolyglot.png"
		        --plugin gtk
        		--output appimage
				WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
			VERBATIM
			)
elseif(SNAP)
	file(MAKE_DIRECTORY "${$SNAPCRAFT_PART_INSTALL}/usr")
	file(MAKE_DIRECTORY "${$SNAPCRAFT_PART_INSTALL}/usr/share")
	file(MAKE_DIRECTORY "${$SNAPCRAFT_PART_INSTALL}/usr/share/opolyglot")
	add_custom_command(TARGET opolyglot POST_BUILD
			COMMAND "${CMAKE_COMMAND}" -E echo
				"copy resources"
			COMMAND "${CMAKE_COMMAND}" -E copy_if_different
				"${CMAKE_CURRENT_SOURCE_DIR}/res/download.xml"
				"${SNAPCRAFT_PART_INSTALL}/usr/share/opolyglot"
			COMMAND "${CMAKE_COMMAND}" -E copy_if_different
				"${CMAKE_CURRENT_SOURCE_DIR}/res/cacert.pem"
				"${SNAPCRAFT_PART_INSTALL}/usr/share/opolyglot"

			VERBATIM
			)



else()	
endif()

set_target_properties(opolyglot PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/bin"
	BUILD_RPATH_USE_ORIGIN TRUE
#BUILD_RPATH "$ORIGIN"
    INSTALL_RPATH "$ORIGIN"
    INSTALL_RPATH_USE_LINK_PATH FALSE
)

target_compile_options(opolyglot PRIVATE -Wall)

set(ASAN_CXX_FLAGS)

if(ASAN)
	set(ASAN_CXX_FLAGS "-g -fsanitize=address,undefined -fno-omit-frame-pointer -fsanitize-address-use-after-scope")
endif()

execute_process(
    COMMAND "${WX_CONFIG_EXECUTABLE}" "${WX_CONFIG_PREFIX}" --cxxflags
    OUTPUT_VARIABLE WX_CXXFLAGS
    RESULT_VARIABLE WX_CONFIG_RESULT
    OUTPUT_STRIP_TRAILING_WHITESPACE
)


if(NOT "${WX_CONFIG_RESULT}" STREQUAL "0")
    message(FATAL_ERROR "Failed to run wx-config --cxxflags")
endif()

execute_process(
    COMMAND "${WX_CONFIG_EXECUTABLE}" "${WX_CONFIG_PREFIX}" --libs
    OUTPUT_VARIABLE WX_LIBS
    RESULT_VARIABLE WX_CONFIG_RESULT
    OUTPUT_STRIP_TRAILING_WHITESPACE
)


if(NOT "${WX_CONFIG_RESULT}" STREQUAL "0")
    message(FATAL_ERROR "Failed to run wx-config --libs")
endif()

if(SNAP)
	if(DEFINED ENV{SNAPCRAFT_PART_INSTALL})
		set(SNAPCRAFT_PART_INSTALL "$ENV{SNAPCRAFT_PART_INSTALL}")
		message(STATUS "SNAPCRAFT_PART_INSTALL: ${SNAPCRAFT_PART_INSTALL}")
	else()
    	message(FATAL_ERROR "Environment variable SNAPCRAFT_PART_INSTALL is not set")
	endif()
	if(DEFINED ENV{SNAPCRAFT_STAGE})
    	set(SNAPCRAFT_STAGE_DIR "$ENV{SNAPCRAFT_STAGE}")
	    message(STATUS "Snapcraft stage: ${SNAPCRAFT_STAGE_DIR}")
	else()
    	message(FATAL_ERROR "Environment variable SNAPCRAFT_STAGE is not set")
	endif()
	if(DEFINED ENV{CRAFT_ARCH_TRIPLET_BUILD_FOR})
    	set(CRAFT_ARCH_TRIPLET_BUILD_FOR "$ENV{CRAFT_ARCH_TRIPLET_BUILD_FOR}")
	    message(STATUS "Snapcraft stage: ${CRAFT_ARCH_TRIPLET_BUILD_FOR}")
	else()
    	message(FATAL_ERROR "Environment variable CRAFT_ARCH_TRIPLET_BUILD_FOR is not set")
	endif()
endif()

if(BUILD_FOR_WINDOWS)
	set(OPOLYGLOT_CXXFLAGS "")
	set(PDFIUM_CXXFLAGS "-I${CMAKE_CURRENT_SOURCE_DIR}/build/mingw64/include")
	set(PDFIUM_LIBS "-L${CMAKE_CURRENT_SOURCE_DIR}/build/mingw64/bin -lpdfium")
	set(BERGAMOT_CXXFLAGS "-I${CMAKE_CURRENT_SOURCE_DIR}/build/mingw64/include -I${CMAKE_CURRENT_SOURCE_DIR}/build/mingw64/include/inference/src -I${CMAKE_CURRENT_SOURCE_DIR}/build/mingw64/include/inference/marian-fork/src -I${CMAKE_CURRENT_SOURCE_DIR}/build/mingw64/include/inference/marian-fork/src/3rd_party -I${CMAKE_CURRENT_SOURCE_DIR}/build/mingw64/include/inference -I${CMAKE_CURRENT_SOURCE_DIR}/build/mingw64/include/inference/3rd_party/ssplit-cpp/src/ssplit
")
	set(BERGAMOT_LIBS "-L${CMAKE_CURRENT_SOURCE_DIR}/build/mingw64/lib -lmarian.dll -lbergamot-translator-source.dll")
elseif(SNAP)
	set(OPOLYGLOT_CXXFLAGS "-D__SNAP")
	set(PDFIUM_CXXFLAGS "-I${SNAPCRAFT_STAGE}/pdfium/include")
	set(PDFIUM_LIBS "-L${SNAPCRAFT_STAGE}/pdfium/lib -lpdfium")
	set(BERGAMOT_CXXFLAGS "-I${SNAPCRAFT_STAGE}/bergamot/inference/src -I${SNAPCRAFT_STAGE}/bergamot/inference/marian-fork/src/ -I${SNAPCRAFT_STAGE}/bergamot/inference/marian-fork/src/3rd_party/ -I${SNAPCRAFT_STAGE}/bergamot/inference/ -I${SNAPCRAFT_STAGE}/bergamot/inference/3rd_party/ssplit-cpp/src/ssplit/")
	set(BERGAMOT_LIBS "-L${SNAPCRAFT_STAGE}/usr/lib/${CRAFT_ARCH_TRIPLET_BUILD_FOR} -lmarian -lbergamot-translator-source")
elseif(FLATPAK)
	set(OPOLYGLOT_CXXFLAGS "-g -D__FLATPAK")
	set(PDFIUM_CXXFLAGS "-I/app/include")
	set(PDFIUM_LIBS "-L/app/lib -lpdfium")
	set(BERGAMOT_CXXFLAGS "-I/app/include/inference/src -I/app/include/inference/marian-fork/src/ -I/app/include/inference/marian-fork/src/3rd_party/ -I/app/include/inference/ -I/app/include/inference/3rd_party/ssplit-cpp/src/ssplit/")
	set(BERGAMOT_LIBS "-L/app/lib -lmarian -lbergamot-translator-source")
else()

	set(OPOLYGLOT_CXXFLAGS "")
	set(PDFIUM_CXXFLAGS "-I${CMAKE_CURRENT_SOURCE_DIR}/build/linux/include")
	set(PDFIUM_LIBS "-L${CMAKE_CURRENT_SOURCE_DIR}/build/linux/lib -lpdfium")
	set(BERGAMOT_CXXFLAGS "-I${CMAKE_CURRENT_SOURCE_DIR}/build/linux/include/inference/src -I${CMAKE_CURRENT_SOURCE_DIR}/build/linux/include/inference/marian-fork/src/ -I${CMAKE_CURRENT_SOURCE_DIR}/build/linux/include/inference/marian-fork/src/3rd_party/ -I${CMAKE_CURRENT_SOURCE_DIR}/build/linux/include/inference/ -I${CMAKE_CURRENT_SOURCE_DIR}/build/linux/include/inference/3rd_party/ssplit-cpp/src/ssplit/")
	set(BERGAMOT_LIBS "-L${CMAKE_CURRENT_SOURCE_DIR}/build/linux/lib -lmarian -lbergamot-translator-source")
	if(APPIMAGE)
		set(OPOLYGLOT_CXXFLAGS "${OPOLYGLOT_CXXFLAGS} -D__APPIMAGE")
	endif()
endif()

if(NOT BUILD_FOR_WINDOWS)
	pkg_check_modules(GTK3 REQUIRED gtk+-3.0)

else()
	set(CMAKE_SYSTEM_NAME Windows)
	set(CMAKE_C_COMPILER   x86_64-w64-mingw32-gcc)
	set(CMAKE_CXX_COMPILER x86_64-w64-mingw32-g++)
	set(CMAKE_RC_COMPILER  x86_64-w64-mingw32-windres)
	set(CMAKE_FIND_ROOT_PATH /opt/mingw64 /usr/x86_64-w64-mingw32)
	set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
	set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
	set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
	set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
	set(GTK3)
	set(GTK3_INCLUDE_DIR)
	set(GTK3_CFLAGS)
	set(GTK3_LIBRARY_DIR)
	set(GTK3_LINK_LIBRARIES)
	set(GTK3_LDFLAGS_OTHER)
endif()

pkg_check_modules(TESSERACT REQUIRED tesseract)
pkg_check_modules(LEPT		REQUIRED lept)
pkg_check_modules(LIBCURL	REQUIRED libcurl)
pkg_check_modules(OPENSSL	REQUIRED openssl)




message(STATUS "${GTK3_INCLUDE_DIRS}")
message(STATUS "${GTK3_CFLAGS}")

# Аналоги OPTIONS і DEBUG_OPTIONS з Makefile.
# Передавай прапорці через крапку з комою або в shell-форматі.
set(OPOLYGLOT_EXTRA_CXX_FLAGS "${OPOLYGLOT_CXXFLAGS} ${ASAN_CXX_FLAGS} ${WX_CXXFLAGS} ${PDFIUM_CXXFLAGS} ${GTK3_CFLAGS} ${TESSERACT_CFLAGS} ${LEPT_CFLAGS} ${LIBCURL_CFLAGS} ${OPENSSL_CFLAGS}" CACHE STRING
    "Додаткові прапорці компілятора; аналог OPTIONS і DEBUG_OPTIONS")
separate_arguments(OPOLYGLOT_EXTRA_CXX_FLAGS_LIST
    NATIVE_COMMAND "${OPOLYGLOT_EXTRA_CXX_FLAGS}")

target_compile_options(opolyglot PRIVATE
	${GTK3_CFLAGS_OTHER}
	${TESSERACT_CFLAGS_OTHER}
	${LEPT_CFLAGS_OTHER}
	${LIBCURL_CFLAGS_OTHER}
	${OPENSSL_CFLAGS_OTHER}
    ${OPOLYGLOT_EXTRA_CXX_FLAGS_LIST}
)


target_include_directories(opolyglot PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_BINARY_DIR}/generated/"
)

# Аналог OPTIONS_LIB і специфічних warning-прапорців для LibOPolyglot.cpp.
set(OPOLYGLOT_LIB_CXX_FLAGS "${BERGAMOT_CXXFLAGS}" CACHE STRING
    "Additional flags for LibOPolyglot.cpp")
separate_arguments(OPOLYGLOT_LIB_CXX_FLAGS_LIST
    NATIVE_COMMAND "${OPOLYGLOT_LIB_CXX_FLAGS}")

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    set_property(SOURCE
        "${CMAKE_CURRENT_SOURCE_DIR}/src/LibOPolyglot.cpp"
        APPEND PROPERTY COMPILE_OPTIONS
        ${OPOLYGLOT_LIB_CXX_FLAGS_LIST}
        -Wno-sign-compare
        -Wno-return-type
        -Wno-reorder
        -Wno-unused-value
        -Wno-deprecated-declarations
        -Wno-template-id-cdtor
        -Wno-comment
        -Wno-unknown-pragmas
    )

    # Відповідає -fPIC у Makefile для цього файла.
	if(NOT BUILD_FOR_WINDOWS)
	    set_property(SOURCE
        	"${CMAKE_CURRENT_SOURCE_DIR}/src/LibOPolyglot.cpp"
    	    APPEND PROPERTY COMPILE_OPTIONS -fPIC
	    )
	endif()
endif()


	target_link_directories(opolyglot PRIVATE
		${TESSERACT_LIBRARY_DIR}
		${LEPT_LIBRARY_DIR}
		${LIBCURL_LIBRARY_DIR}
		${OPENSSL_LIBRARY_DIR}
		${GTK3_LIBRARY_DIR}
		)

	target_link_libraries(opolyglot PRIVATE
		${GTK3_LINK_LIBRARIES}
		${TESSERACT_LINK_LIBRARIES}
		${LEPT_LINK_LIBRARIES}
		${LIBCURL_LINK_LIBRARIES}
		${OPENSSL_LINK_LIBRARIES}
		)

	target_link_options(opolyglot PRIVATE
		${TESSERACT_LDFLAGS_OTHER}
		${LEPT_LDFLAGS_OTHER}
		${LIBCURL_LDFLAGS_OTHER}
		${OPENSSL_LDFLAGS_OTHER}
		${GTK3_LDFLAGS_OTHER}
		)

	include("${CMAKE_CURRENT_LIST_DIR}/cmake/functions.cmake")
	add_link_flags_from_string(opolyglot "${WX_LIBS}")
	add_link_flags_from_string(opolyglot "${BERGAMOT_LIBS}")
	add_link_flags_from_string(opolyglot "${PDFIUM_LIBS}")

	#For snap view snap/snapcraft.yaml.in
	if(NOT SNAP)
		add_dependencies(opolyglot compile-po)
	endif()
else()
#Building dependencies
if(BUILD_FOR_WINDOWS)
	message(STATUS "Build for Windows")
	set(CMAKE_FIND_LIBRARY_SUFFIXES ".dll.a" ".a" ".lib")
	file(MAKE_DIRECTORY
			${CMAKE_CURRENT_SOURCE_DIR}/build/mingw64/bin
			${CMAKE_CURRENT_SOURCE_DIR}/build/mingw64/lib
			${CMAKE_CURRENT_SOURCE_DIR}/build/mingw64/include
			${CMAKE_CURRENT_SOURCE_DIR}/build/mingw64/lib/pkgconfig
		)

	set(MY_PREFIX	"${CMAKE_CURRENT_SOURCE_DIR}/build/mingw64")
	get_filename_component(MY_PREFIX "${MY_PREFIX}" ABSOLUTE)
	set(MINGW_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/build/mingw64")
	get_filename_component(MINGW_ROOT "${MINGW_ROOT}" ABSOLUTE)
	message(STATUS "MY_PREFIX:" ${MY_PREFIX})
	message(STATUS "MINGW_ROOT:" ${MINGW_ROOT})
	set(TOOLCHAIN_FILE "${CMAKE_BINARY_DIR}/toolchain-mingw.cmake")

	
	file(GENERATE
			OUTPUT "${TOOLCHAIN_FILE}"
			CONTENT "
			get_filename_component(MINGW_ROOT \"${MINGW_ROOT}\" REALPATH)

			set(CMAKE_SYSTEM_NAME Windows)
			set(CMAKE_C_COMPILER   x86_64-w64-mingw32-gcc)
			set(CMAKE_CXX_COMPILER x86_64-w64-mingw32-g++)
			set(CMAKE_RC_COMPILER  x86_64-w64-mingw32-windres)

			set(CMAKE_FIND_ROOT_PATH \"\${MINGW_ROOT}\" \"/usr/x86_64-w64-mingw32\")
			set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
			set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
			set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
			set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
			"
			NEWLINE_STYLE UNIX
		)

	set(PDFIUM_FILE "pdfium-win-x64.tgz")
	set(PDFIUM_URL	"${PDFIUM_URL_MINGW}")
	set(PDFIUM_SHA	"SHA256=${PDFIUM_SHA256_MINGW}")
else()
	message(STATUS "Build for Linux")
	file(MAKE_DIRECTORY
			${CMAKE_CURRENT_SOURCE_DIR}/build/linux/bin
			${CMAKE_CURRENT_SOURCE_DIR}/build/linux/lib
			${CMAKE_CURRENT_SOURCE_DIR}/build/linux/include
			${CMAKE_CURRENT_SOURCE_DIR}/build/linux/lib/pkgconfig
		)

	set(PKG_CFLAGS "$ENV{CFLAGS} -fPIC")
	string(STRIP "${PKG_CFLAGS}" PKG_CFLAGS)

	set(MY_PREFIX	"${CMAKE_CURRENT_SOURCE_DIR}/build/linux")
	get_filename_component(MY_PREFIX "${MY_PREFIX}" ABSOLUTE)
	set(CMAKE_FIND_ROOT_PATH
			"${MY_PREFIX}"
	   )
	set(PDFIUM_FILE "pdfium-linux-x64.tgz")
	set(PDFIUM_URL "${PDFIUM_URL_LINUX}")
	set(PDFIUM_SHA	"SHA256=${PDFIUM_SHA256_LINUX}")
endif()

cmake_host_system_information(RESULT NUMBER_JOBS QUERY NUMBER_OF_LOGICAL_CORES)


if(POLICY CMP0135)
	cmake_policy(SET CMP0135 NEW)
endif()

include(ExternalProject)


ExternalProject_Add(
		zlib
		GIT_REPOSITORY https://github.com/madler/zlib.git
		GIT_TAG        ${ZLIB_VERSION}
		CMAKE_ARGS     
		$<$<BOOL:${BUILD_FOR_WINDOWS}>:-DCMAKE_TOOLCHAIN_FILE=${TOOLCHAIN_FILE}>
		-DCMAKE_PREFIX_PATH=${MY_PREFIX}
		-DCMAKE_INSTALL_PREFIX=${MY_PREFIX}
		)


if(BUILD_FOR_WINDOWS)
	message(STATUS "PCRE2 build for windows")
	set(PCRE_CFLAGS "$ENV{CFLAGS}")
	set(PCRE_HOST	"--host=x86_64-w64-mingw32")
	ExternalProject_Add(
			pcre2
			GIT_REPOSITORY https://github.com/PCRE2Project/pcre2.git
			GIT_TAG        ${PCRE2_VERSION}
			GIT_SHALLOW    TRUE
			UPDATE_DISCONNECTED TRUE
			DEPENDS	zlib	
			BUILD_IN_SOURCE TRUE
			CONFIGURE_COMMAND
			${CMAKE_COMMAND} -E env "CFLAGS=${PCRE_CFLAGS}"
			/bin/sh -c
			"ls && ./autogen.sh && ./configure --prefix=${MY_PREFIX} ${PCRE_HOST} --build=x86_64-linux-gnu"
			USES_TERMINAL_CONFIGURE TRUE
			BUILD_COMMAND make -j${NUMBER_JOBS}
			INSTALL_COMMAND make install
			)
else()
	message(STATUS "PCRE2 build linux")
	ExternalProject_Add(
			pcre2
			GIT_REPOSITORY https://github.com/PCRE2Project/pcre2.git
			GIT_TAG        ${PCRE2_VERSION}
			GIT_SHALLOW    TRUE
			UPDATE_DISCONNECTED TRUE
			DEPENDS	zlib	
			CMAKE_ARGS     
			-DCMAKE_PREFIX_PATH=${MY_PREFIX}
			-DCMAKE_INSTALL_PREFIX=${MY_PREFIX}
			-DCMAKE_POSITION_INDEPENDENT_CODE=ON
			-DCMAKE_BUILD_TYPE=Release
			-DPCRE2_BUILD_PCRE2GREP=OFF
			-DPCRE2_BUILD_TESTS=OFF
			)
endif()


ExternalProject_Add(
		libjpeg-turbo
		GIT_REPOSITORY	https://github.com/libjpeg-turbo/libjpeg-turbo.git
		GIT_TAG			${JPEGTURBO_VERSION}
		CMAKE_ARGS
		$<$<BOOL:${BUILD_FOR_WINDOWS}>:-DCMAKE_TOOLCHAIN_FILE=${TOOLCHAIN_FILE}>
		-DCMAKE_PREFIX_PATH=${MY_PREFIX}
		-DCMAKE_SYSTEM_PROCESSOR=x86_64 
		-DCMAKE_INSTALL_PREFIX=${MY_PREFIX}
		-DCMAKE_POSITION_INDEPENDENT_CODE=ON
		-DENABLE_SHARED=OFF
		-DENABLE_STATIC=ON
		-DWITH_JPEG8=ON
		)


if(BUILD_FOR_WINDOWS)
	set(JBIGKIT_ENV
			${CMAKE_COMMAND} -E env
			CC=x86_64-w64-mingw32-gcc
			AR=x86_64-w64-mingw32-ar
			RANLIB=x86_64-w64-mingw32-ranlib)
	set(JBIGKIT_MAKE "CC=x86_64-w64-mingw32-gcc")
	else()
set(JBIGKIT_ENV ${CMAKE_COMMAND} -E env)
	set(JBIGKIT_MAKE "")
endif()
ExternalProject_Add(
		jbigkit
		GIT_REPOSITORY	https://www.cl.cam.ac.uk/~mgk25/git/jbigkit
		GIT_TAG			${JBIGKIT_VERSION}
		#URL				https://www.cl.cam.ac.uk/~mgk25/jbigkit/download/jbigkit-2.2.tar.gz
		BUILD_IN_SOURCE TRUE
		CONFIGURE_COMMAND ""
		BUILD_COMMAND 
		${JBIGKIT_ENV}
		make -C ./libjbig ${JBIGKIT_MAKE}
		INSTALL_COMMAND sh -c "cp ./libjbig/*.h ${MY_PREFIX}/include/ && cp ./libjbig/*.a ${MY_PREFIX}/lib/"
		BUILD_BYPRODUCTS ${MY_PREFIX}/lib/libjbig.a
		)

ExternalProject_Add(
		libtiff
		GIT_REPOSITORY	https://gitlab.com/libtiff/libtiff.git
		GIT_TAG			${LIBTIFF_VERSION}
		DEPENDS			zlib jbigkit libjpeg-turbo
		CMAKE_ARGS
		$<$<BOOL:${BUILD_FOR_WINDOWS}>:-DCMAKE_TOOLCHAIN_FILE=${TOOLCHAIN_FILE}>
		-DCMAKE_PREFIX_PATH=${MY_PREFIX}
		-DCMAKE_BUILD_TYPE=Release
		-DCMAKE_INSTALL_PREFIX=${MY_PREFIX}
		-DCMAKE_INSTALL_LIBDIR=lib
		-DCMAKE_C_FLAGS=-I${MY_PREFIX}/include
		-DCMAKE_EXE_LINKER_FLAGS=-L${MY_PREFIX}/lib
		-DCMAKE_SHARED_LINKER_FLAGS=-L${MY_PREFIX}/lib
		-Dtiff-deprecated=OFF
		)

ExternalProject_Add(
		libpng
		GIT_REPOSITORY	git://git.code.sf.net/p/libpng/code
		GIT_TAG			${LIBPNG_VERSION}
		DEPENDS			zlib
		CMAKE_ARGS
		$<$<BOOL:${BUILD_FOR_WINDOWS}>:-DCMAKE_TOOLCHAIN_FILE=${TOOLCHAIN_FILE}>
		-DCMAKE_PREFIX_PATH=${MY_PREFIX}
		-DZLIB_ROOT=${MY_PREFIX}
		-DCMAKE_INSTALL_PREFIX=${MY_PREFIX}
		)

if(BUILD_FOR_WINDOWS)
	set(OPENSSL_TARGET mingw64)
	set(OPENSSL_CROSS_ARGS
			"--cross-compile-prefix=x86_64-w64-mingw32-"
	   )
	set(OPENSSL_BYPRODUCTS
			"${MY_PREFIX}/lib/libssl.dll"
			"${MY_PREFIX}/lib/libcrypto.dll"
	   )
else()
	set(OPENSSL_TARGET linux-x86_64)
	set(OPENSSL_CROSS_ARGS)
	set(OPENSSL_BYPRODUCTS
			"${MY_PREFIX}/lib/libssl.so"
			"${MY_PREFIX}/lib/libcrypto.so"
	   )
endif()
ExternalProject_Add(
	openssl
	GIT_REPOSITORY	https://github.com/openssl/openssl.git
	GIT_TAG			${OPENSSL_VERSION}
	DEPENDS			zlib
	BUILD_IN_SOURCE TRUE
  	CONFIGURE_COMMAND ./Configure 
		${OPENSSL_TARGET}
    	--prefix=${MY_PREFIX}
    	--openssldir=${MY_PREFIX}
    	shared
		zlib
		--with-zlib-include=${MY_PREFIX}/include
		--with-zlib-lib=${MY_PREFIX}/lib
    	no-unit-test
    	no-idea
    	no-tests
    	-fPIC
    	--libdir=lib
    	-static-libgcc
		${OPENSSL_CROSS_ARGS}
  	BUILD_COMMAND  make -j${NUMBER_JOBS}
  	INSTALL_COMMAND make install
  	BUILD_BYPRODUCTS 
		${OPENSSL_BYPRODUCTS}
		)

if(BUILD_FOR_WINDOWS)
	set(LIBPSL_CONFIGURE_ARGS
			"--host=x86_64-w64-mingw32")
else()
	set(LIBPSL_CONFIGURE_ARGS)
endif()
ExternalProject_Add(
	libpsl
#URL			https://github.com/rockdaboot/libpsl/releases/download/0.23.3/libpsl-0.23.3.tar.gz
#BUILD_IN_SOURCE TRUE
	GIT_REPOSITORY	https://github.com/rockdaboot/libpsl
	GIT_TAG			${LIBPSL_VERSION}
	BUILD_IN_SOURCE	TRUE
	CONFIGURE_COMMAND 
		${CMAKE_COMMAND} -E env "CFLAGS=${PKG_CFLAGS}"
		/bin/sh -c
        "./autogen.sh && ./configure ${LIBPSL_CONFIGURE_ARGS} --build=x86_64-linux-gnu --prefix=${MY_PREFIX} --enable-static --disable-shared --disable-idn --disable-runtime --enable-builtin"		
	USES_TERMINAL_CONFIGURE TRUE
	BUILD_COMMAND make -j${NUMBER_JOBS}
	INSTALL_COMMAND	make install
	BUILD_BYPRODUCTS ${MY_PREFIX}/lib/libpsl.a
	)

ExternalProject_Add(
	curl
	GIT_REPOSITORY	https://github.com/curl/curl.git
	GIT_TAG			${CURL_VERSION}
	DEPENDS			openssl libpsl
	CMAKE_ARGS
		$<$<BOOL:${BUILD_FOR_WINDOWS}>:-DCMAKE_TOOLCHAIN_FILE=${TOOLCHAIN_FILE}>
		-DCMAKE_PREFIX_PATH=${MY_PREFIX}
		-DCMAKE_INSTALL_PREFIX=${MY_PREFIX} 
		-DCMAKE_INSTALL_LIBDIR=lib 
   		-DBUILD_SHARED_LIBS=ON 
    	-DCURL_USE_MBEDTLS=OFF 
   		-DCURL_USE_OPENSSL=ON
		-DCURL_LIBCURL_VERSIONED_SYMBOLS=ON
		)

if(BUILD_FOR_WINDOWS)
	set(WXWIDGETS_CONFIG "--host=x86_64-w64-mingw32 PKG_CONFIG_PATH=${MY_PREFIX} PKG_CONFIG_LIBDIR=${MY_PREFIX}/lib/pkgconfig")
else()
	set(WXWIDGETS_CONFIG "--build=x86_64-linux-gnu --without-wayland --enable-utf8")
endif()
ExternalProject_Add(
	wxwidgets
	GIT_REPOSITORY	https://github.com/wxWidgets/wxWidgets
	GIT_TAG			${WXWIDGETS_VERSION}
	DEPENDS			zlib libpng libtiff libjpeg-turbo
	BUILD_IN_SOURCE TRUE
	CONFIGURE_COMMAND
		/bin/sh -c
		"./autogen.sh && ./configure --prefix=${MY_PREFIX} ${WXWIDGETS_CONFIG} --enable-monolithic --without-opengl "
	USES_TERMINAL_CONFIGURE TRUE
	BUILD_COMMAND make -j${NUMBER_JOBS}
	INSTALL_COMMAND make install
	)

ExternalProject_Add(
	leptonica
	GIT_REPOSITORY	https://github.com/DanBloomberg/leptonica
	GIT_TAG			${LEPTONICA_VERSION}
	DEPENDS			zlib libtiff libpng
	CMAKE_ARGS
		$<$<BOOL:${BUILD_FOR_WINDOWS}>:-DCMAKE_TOOLCHAIN_FILE=${TOOLCHAIN_FILE}>
		-DCMAKE_PREFIX_PATH=${MY_PREFIX}
		-DCMAKE_INSTALL_PREFIX=${MY_PREFIX} 
		-DCMAKE_INSTALL_LIBDIR=lib
		-DENABLE_GIF=OFF 
		-DENABLE_WEBP=OFF 
		-DENABLE_OPENJPEG=OFF
		-DBUILD_SHARED_LIBS=ON 
		-DSW_BUILD=OFF 
		)
if(BUILD_FOR_WINDOWS)
	ExternalProject_Add_Step(leptonica rename_pc
    	COMMAND
	        ${CMAKE_COMMAND} -E rename
        	"${MY_PREFIX}/lib/pkgconfig/lept_Release.pc"
    	    "${MY_PREFIX}/lib/pkgconfig/lept.pc"
	    DEPENDEES install
    	COMMENT "Renaming lept_Release.pc to lept.pc"
		)
endif()

if(BUILD_FOR_WINDOWS)
	set(TESSERACT_HOST "--host=x86_64-w64-mingw32")
	set(TESSERACT_LIBS "LEPTONICA_CFLAGS=\"-I${MY_PREFIX}/include/leptonica\" LEPTONICA_LIBS=\"-L${MY_PREFIX}/lib -lleptonica.dll\"")
else()
	set(TESSERACT_HOST "")
	set(TESSERACT_LIBS "LEPTONICA_CFLAGS=\"-I${MY_PREFIX}/include/leptonica\" LEPTONICA_LIBS=\"-L${MY_PREFIX}/lib -lleptonica\"")
endif()
ExternalProject_Add(
	tesseract
	GIT_REPOSITORY	https://github.com/tesseract-ocr/tesseract
	GIT_TAG			${TESSERACT_VERSION}
	DEPENDS			leptonica
	BUILD_IN_SOURCE	TRUE
	CONFIGURE_COMMAND
		 ${CMAKE_COMMAND} -E env
		"PKG_CONFIG_PATH=${MY_PREFIX}/lib/pkgconfig:$PKG_CONFIG_PATH"
        /bin/sh -c
        "set -e && echo \"${TESSERACT_LIBS}\" && ./autogen.sh && ${TESSERACT_LIBS} ./configure LDFLAGS=\"-L${MY_PREFIX}/lib -static-libstdc++ -static-libgcc\" ${TESSERACT_HOST} --disable-debug --build=x86_64-linux-gnu --without-curl --prefix=${MY_PREFIX}"
	USES_TERMINAL_CONFIGURE TRUE
	BUILD_COMMAND make -j${NUMBER_JOBS}
	INSTALL_COMMAND make install
	)

ExternalProject_Add(
	openblas
	GIT_REPOSITORY	https://github.com/OpenMathLib/OpenBLAS
	GIT_TAG			${OPENBLAS_VERSION}
	CMAKE_ARGS
		$<$<BOOL:${BUILD_FOR_WINDOWS}>:-DCMAKE_TOOLCHAIN_FILE=${TOOLCHAIN_FILE}>
		-DCMAKE_PREFIX_PATH=${MY_PREFIX}
		-DCMAKE_INSTALL_PREFIX=${MY_PREFIX}
		-DCMAKE_BUILD_TYPE=Release  
		-DDYNAMIC_ARCH=0 
		-DBINARY=64 
		-DTARGET=CORE2 
		-DNO_AVX=1 
		-DNO_AVX2=1 
		-DUSE_THREAD=0 
		-DNO_AFFINITY=1 
		-DBUILD_SHARED_LIBS=ON 
		-DNOFORTRAN=1 
		-DCMAKE_INSTALL_LIBDIR=lib 
		)

if(BUILD_FOR_WINDOWS)
	set(BERGAMOT_PATH
			"${CMAKE_CURRENT_SOURCE_DIR}/patch/translations.mingw.patch")
else()
	set(BERGAMOT_PATH
			"${CMAKE_CURRENT_SOURCE_DIR}/patch/translations.patch")
endif()
ExternalProject_Add(
	bergamot
	GIT_REPOSITORY	https://github.com/mozilla/translations/
	GIT_TAG			${BERGAMOT_VERSION}
	DEPENDS 		openblas pcre2
	BUILD_IN_SOURCE	TRUE
	PATCH_COMMAND
		/bin/sh -c
		" echo \"${BERGAMOT_PATH}\" && git apply ${BERGAMOT_PATH}"
	USES_TERMINAL_CONFIGURE TRUE
	LIST_SEPARATOR	"|"
	CMAKE_ARGS
		$<$<BOOL:${BUILD_FOR_WINDOWS}>:-DCMAKE_TOOLCHAIN_FILE=${TOOLCHAIN_FILE}>
		-DCMAKE_PREFIX_PATH=${MY_PREFIX}
		-DCMAKE_INSTALL_PREFIX=${MY_PREFIX}
		-DSSPLIT_USE_INTERNAL_PCRE2=OFF
		-DCOMPILE_LIBRARY_ONLY=ON 
		-DCMAKE_SYSTEM_PROCESSOR=x86_64 
		-DBUILD_ARCH=core2 
		-DUSE_THREAD=ON 
		-DCMAKE_BUILD_TYPE=Release 
		-DCMAKE_INCLUDE_PATH=${MY_PREFIX}/include/openblas|${MY_PREFIX}/include
		"-DCMAKE_EXE_LINKER_FLAGS:STRING=-static-libstdc++ -static-libgcc"
	INSTALL_COMMAND ""
	)
ExternalProject_Add_Step(bergamot copy_inference
    COMMAND
        "${CMAKE_COMMAND}" -E copy_directory
        "<SOURCE_DIR>/inference"
        "${MY_PREFIX}/include/inference"

    DEPENDEES
        patch

    DEPENDERS
        configure

    WORKING_DIRECTORY
        <SOURCE_DIR>

    COMMENT
        "Copying Bergamot inference directory to ${MY_PREFIX}/include/inference"
		)
if(BUILD_FOR_WINDOWS)
    ExternalProject_Add_Step(bergamot copy_outputs
        COMMAND "${CMAKE_COMMAND}" -E make_directory
                "${MY_PREFIX}/bin"
        COMMAND "${CMAKE_COMMAND}" -E make_directory
                "${MY_PREFIX}/lib"

        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "<SOURCE_DIR>/inference/marian-fork/src/libmarian.dll"
                "${MY_PREFIX}/bin/libmarian.dll"

        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "<SOURCE_DIR>/inference/src/translator/libbergamot-translator-source.dll"
                "${MY_PREFIX}/bin/libbergamot-translator-source.dll"

        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "<SOURCE_DIR>/libmarian.dll.a"
                "${MY_PREFIX}/lib/libmarian.dll.a"

        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "<SOURCE_DIR>/inference/src/translator/libbergamot-translator-source.dll.a"
                "${MY_PREFIX}/lib/libbergamot-translator-source.dll.a"

        DEPENDEES build
        DEPENDERS install
        WORKING_DIRECTORY <SOURCE_DIR>
        COMMENT "Copying Bergamot Windows libraries"
    )
else()
    ExternalProject_Add_Step(bergamot copy_outputs
        COMMAND "${CMAKE_COMMAND}" -E make_directory
                "${MY_PREFIX}/lib"

        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "<SOURCE_DIR>/libmarian.so"
                "${MY_PREFIX}/lib/libmarian.so"

        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "<SOURCE_DIR>/inference/src/translator/libbergamot-translator-source.so"
                "${MY_PREFIX}/lib/libbergamot-translator-source.so"

        DEPENDEES build
        DEPENDERS install
        WORKING_DIRECTORY <SOURCE_DIR>
        COMMENT "Copying Bergamot Linux libraries"
    )
endif()

ExternalProject_Add(
		pdfium_prebuilt               
		URL	  ${PDFIUM_URL}
		URL_HASH	${PDFIUM_SHA}
		CONFIGURE_COMMAND ""          
		INSTALL_COMMAND ""            
		CONFIGURE_COMMAND   ${CMAKE_COMMAND} -E echo "skip configure"
		BUILD_COMMAND       ${CMAKE_COMMAND} -E echo "skip build"
		INSTALL_COMMAND     ${CMAKE_COMMAND} -E echo "skip install"
		UPDATE_COMMAND ""
		PATCH_COMMAND ""
		SOURCE_SUBDIR ""               
	    DOWNLOAD_DIR "${CMAKE_BINARY_DIR}/_downloads"
    	SOURCE_DIR "${CMAKE_BINARY_DIR}/_src/pdfium"
	    BINARY_DIR "${CMAKE_BINARY_DIR}/_build/pdfium"
		BUILD_COMMAND
			${CMAKE_COMMAND} -E echo "Unpack pdfium…"
			&& tar xvf "${CMAKE_BINARY_DIR}/_downloads/${PDFIUM_FILE}"
			--strip-components=0
			-C "${MY_PREFIX}"
		)

add_custom_target(build_deps
    DEPENDS zlib pcre2 jbigkit libjpeg-turbo libtiff libpng openssl libpsl curl wxwidgets leptonica tesseract openblas bergamot pdfium_prebuilt 
	)
endif()

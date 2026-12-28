cmake_minimum_required(VERSION 3.27)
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


set(ZLIB_URL			"https://github.com/madler/zlib/releases/download/v1.4/zlib-1.4.tar.gz")
set(ZLIB_SHA256			"02dd159783677a749c04adbdd02b55b8a2bcc7e054f51b76b549199a916ad584")
set(PCRE2_URL			"https://github.com/PCRE2Project/pcre2/releases/download/pcre2-10.50/pcre2-10.50.tar.gz")
set(PCRE2_SHA256		"6b82c13aec938cc8187e31d067277160ebd2262524c3ecd2dbf392511d623e4d")
set(JPEGTURBO_URL		"https://github.com/libjpeg-turbo/libjpeg-turbo/releases/download/3.2.2/libjpeg-turbo-3.2.2.tar.gz")
set(JPEGTURBO_SHA256	"6d47c2b56790451c118a7a5d6a905c7a0f0ca51ba7adeaf5321f576d95ed385a")
set(JBIGKIT_URL			"https://www.cl.cam.ac.uk/~mgk25/jbigkit/download/jbigkit-2.2.tar.gz")
set(JBIGKIT_SHA256		"3302109c93b7befbffa3cfe8bceb4355f19dea0ee7dcb5f33710b1648bf6645c")
set(WXWIDGETS_URL		"https://github.com/wxWidgets/wxWidgets/releases/download/v3.4.0/wxWidgets-3.4.0.tar.bz2")
set(WXWIDGETS_SHA256	"e23668b201f7be4379db70006e307414657a1739300c3720f5915947533031f9")
set(TESSERACT_URL		"https://github.com/tesseract-ocr/tesseract/archive/refs/tags/5.5.6.tar.gz")
set(TESSERACT_SHA256	"0344a7f4dee60cb59aa3898537db71e704657e7ed5d1ab3d4abf21f15c8a6cdd")
set(LIBTIFF_URL			"https://download.osgeo.org/libtiff/tiff-4.7.2.tar.gz")
set(LIBTIFF_SHA256		"672bd7d10aee4606171afb864f3570b83340f6a33e2c186dc0512f7145ffdf6a")
set(LIBPNG_URL			"http://prdownloads.sourceforge.net/libpng/libpng-1.6.59.tar.gz?download")
set(LIBPNG_SHA256		"86a3e4b501f7f50e392c4e456ea158893e9a595b1c63eb88c7bb9f6cf8772dad")
set(OPENSSL_URL			"https://github.com/openssl/openssl/releases/download/openssl-3.5.10/openssl-3.5.10.tar.gz")
set(OPENSSL_SHA256		"809c73022dfbda5dc7c6c6908cb838d59cbbace61c02f4e6b5cbf0b3c456ca03")
set(LIBPSL_VERSION		"0.23.3")
set(CURL_URL			"https://curl.se/download/curl-8.24.0.tar.gz")
set(CURL_SHA256			"879678355aba249bff88332d297dae28c606dbd435720faa52d166c2abf15ef4")
set(LEPTONICA_URL		"https://github.com/DanBloomberg/leptonica/releases/download/1.87.0/leptonica-1.87.0.tar.gz")
set(LEPTONICA_SHA256	"c73363397f96eb1295602bf44d708a994ad42046c791bf03ea0505d829bdb6a7")
set(OPENBLAS_URL		"https://github.com/OpenMathLib/OpenBLAS/releases/download/v0.3.34/OpenBLAS-0.3.34.tar.gz")
set(OPENBLAS_SHA256		"cd7e129868320cc2d033afa920e31202dfe0b8066a5b66661900ccc0f197dfed")
set(BERGAMOT_VERSION	"69c16b73f5e907466799d79e14b8df2241479c41")
set(PDFIUM_VERSION		"162.0.8230.0")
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

	
#Configuration build systemp
if(BUILD_FOR_WINDOWS)
	set(CMAKE_SYSTEM_NAME Windows)
	set(CMAKE_C_COMPILER   x86_64-w64-mingw32-gcc)
	set(CMAKE_CXX_COMPILER x86_64-w64-mingw32-g++)
	set(CMAKE_RC_COMPILER  x86_64-w64-mingw32-windres)
	set(CMAKE_FIND_ROOT_PATH /opt/mingw64 /usr/x86_64-w64-mingw32 "${CMAKE_CURRENT_SOURCE_DIR}/build/mingw64")
	set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
	set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
	set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
	set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
	execute_process(
			COMMAND ${CMAKE_C_COMPILER} --version
			OUTPUT_VARIABLE GCC_VERSION
			OUTPUT_STRIP_TRAILING_WHITESPACE
			)
	message("Mingw version: ${GCC_VERSION}")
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
else()
	unset(PC_DIR)
endif()

if(NOT BUILD_DEPS)
	message(STATUS "-----------CONFIGURATION BUILD FOR OPOLYGLOT------------------------")


	if(SNAP)
		message(STATUS "Configure SNAP environment")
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
	message(STATUS "${CMAKE_PREFIX_PATH}")
	#configure path wxWidgets
	if(BUILD_FOR_WINDOWS)
		set(CMAKE_FIND_LIBRARY_SUFFIXES ".dll.a" ".a" ".lib")
		set(wxWidgets_ROOT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/build/mingw64")
		set(CMAKE_PREFIX_PATH "${CMAKE_CURRENT_SOURCE_DIR}/build/mingw64")
		set(wxWidgets_CONFIG_OPTIONS --prefix="${CMAKE_CURRENT_SOURCE_DIR}/build/mingw64")
	elseif(SNAP)
		set(wxWidgets_ROOT_DIR "${SNAPCRAFT_PART_INSTALL}/usr")
		set(CMAKE_PREFIX_PATH "${SNAPCRAFT_PART_INSTALL}/usr")
		set(wxWidgets_CONFIG_OPTIONS --prefix="${SNAPCRAFT_PART_INSTALL}/usr")
	elseif(FLATPAK)
		set(wxWidgets_ROOT_DIR "/app")
		set(CMAKE_PREFIX_PATH "/app")
		set(wxWidgets_CONFIG_OPTIONS --prefix="/app")
	else()
		set(wxWidgets_ROOT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/build/linux")
		set(CMAKE_PREFIX_PATH "${CMAKE_CURRENT_SOURCE_DIR}/build/linux")
		set(wxWidgets_CONFIG_OPTIONS --prefix="${CMAKE_CURRENT_SOURCE_DIR}/build/linux")
	endif()
	
	find_package(PkgConfig REQUIRED)
	find_package(wxWidgets REQUIRED COMPONENT mono)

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
    	"${CMAKE_SOURCE_DIR}/cmake/Version.h.in"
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



	find_program(MSGFMT_EXECUTABLE NAMES msgfmt REQUIRED)

	set(MO_FILES)

	foreach(LOCALE IN LISTS LOCALES)
		set(PO_FILE
        	"${CMAKE_CURRENT_SOURCE_DIR}/src/locale/${LOCALE}/opolyglot.po")
		if(FLATPAK)
		    set(MO_DIR
    		    "/app/locale/${LOCALE}")
		    set(MO_FILE
	   		    "${MO_DIR}/opolyglot.mo")
		elseif(SNAP)
			set(MO_DIR
				"${SNAPCRAFT_PART_INSTALL}/usr/share/locale/${LOCALE}")
			set(MO_FILE
				"${MOD_DIR}/LC_MESSAGES/opolyglot.po")
		else()
	   		set(MO_DIR
        		"${CMAKE_CURRENT_SOURCE_DIR}/bin/locale/${LOCALE}")
		    set(MO_FILE
    		    "${MO_DIR}/opolyglot.mo")
		endif()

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

	if(BUILD_FOR_WINDOWS)
		enable_language(RC)
	    target_sources(opolyglot PRIVATE
    	    src/resource.rc
	    )
	endif()

	file(MAKE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/bin")
	file(MAKE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/bin/res")
	if(BUILD_FOR_WINDOWS)
		message(STATUS "Generate bin/setup.iss")
		configure_file(
	    	"${CMAKE_CURRENT_SOURCE_DIR}/cmake/setup.iss.in"
		    "${CMAKE_CURRENT_SOURCE_DIR}/bin/setup.iss"
    		@ONLY
			)	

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
				"${CMAKE_CURRENT_SOURCE_DIR}/bin/LICENSES.txt"
			COMMAND "${CMAKE_COMMAND}" -E copy_if_different
				"${CMAKE_CURRENT_SOURCE_DIR}/res/download.xml"
				"${CMAKE_CURRENT_SOURCE_DIR}/bin/res"
			VERBATIM
			)
	elseif(FLATPAK)
		file(MAKE_DIRECTORY "/app/share/opolyglot")
		add_custom_command(TARGET opolyglot POST_BUILD
			COMMAND "${CMAKE_COMMAND}" -E echo
				"copy resources"
			COMMAND "${CMAKE_COMMAND}" -E copy_if_different
				"${CMAKE_CURRENT_SOURCE_DIR}/bin/opolyglot"
				"/app/bin"
			COMMAND "${CMAKE_COMMAND}" -E copy_if_different
				"${CMAKE_CURRENT_SOURCE_DIR}/res/download.xml"
				"/app/share/opolyglot"
			COMMAND "${CMAKE_COMMAND}" -E copy_if_different
				"${CMAKE_CURRENT_SOURCE_DIR}/res/cacert.pem"
				"/app/share/opolyglot"
			COMMAND "${CMAKE_COMMAND}" -E copy_if_different
				"${CMAKE_CURRENT_SOURCE_DIR}/doc/LICENSES.flatpak.txt"
				"/app/share/opolyglot/LICENSES.txt"
			COMMAND "${CMAKE_COMMAND}" -E copy_if_different
				"${CMAKE_CURRENT_SOURCE_DIR}/README.md"
				"/app/share/opolyglot"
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
			COMMAND "${CMAKE_COMMAND}" -E copy_if_different
				"${CMAKE_CURRENT_SOURCE_DIR}/doc/LICENSES.snap.txt"
				"${SNAPCRAFT_PART_INSTALL}/LICENSES.txt"
			COMMAND "${CMAKE_COMMAND}" -E copy_if_different
				"${CMAKE_CURRENT_SOURCE_DIR}/README.md"
				"${SNAPCRAFT_PART_INSTALL}/"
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



	if(BUILD_FOR_WINDOWS)
		set(OPOLYGLOT_CXXFLAGS "")
	elseif(SNAP)
		set(OPOLYGLOT_CXXFLAGS "-D__SNAP")
	elseif(FLATPAK)
		set(OPOLYGLOT_CXXFLAGS "-g -O0 -D__FLATPAK")
	elseif(APPIMAGE)
		set(OPOLYGLOT_CXXFLAGS "-D_APPIMAHE")
	else()
		set(OPOLYGLOT_CXXFLAGS "")
	endif()

	if(BUILD_FOR_WINDOWS)
		pkg_check_modules(DEPS REQUIRED IMPORTED_TARGET tesseract lept libcurl openssl pdfium)
	else()
		pkg_check_modules(DEPS REQUIRED IMPORTED_TARGET tesseract lept libcurl openssl pdfium gtk+-3.0)
	endif()
	pkg_check_modules(BERGAMOT REQUIRED bergamot)


	# Analogs of OPTIONS and DEBUG_OPTIONS from Makefile.
	# Pass flags separated by semicolons or in shell format.
	set(OPOLYGLOT_EXTRA_CXX_FLAGS "${OPOLYGLOT_CXXFLAGS} ${ASAN_CXX_FLAGS}" CACHE STRING
    	"Additional compiler flags; analogue of OPTIONS and DEBUG_OPTIONS")
	separate_arguments(OPOLYGLOT_EXTRA_CXX_FLAGS_LIST
    	NATIVE_COMMAND "${OPOLYGLOT_EXTRA_CXX_FLAGS}")

	target_compile_options(opolyglot PRIVATE
    	${OPOLYGLOT_EXTRA_CXX_FLAGS_LIST}
		${DEPS_CFLAGS_OTHER}
		)


	target_include_directories(opolyglot PRIVATE
    	"${CMAKE_CURRENT_SOURCE_DIR}/src"
	    "${CMAKE_BINARY_DIR}/generated/"
		${wxWidgets_INCLUDE_DIRS}
		${DEPS_INCLUDE_DIRS}
		)

	# Analogue of OPTIONS_LIB and specific warning flags for LibOPolyglot.cpp.
	set(OPOLYGLOT_LIB_CXX_FLAGS "${BERGAMOT_CFLAGS_OTHER}" CACHE STRING
    	"Additional flags for LibOPolyglot.cpp")
	separate_arguments(OPOLYGLOT_LIB_CXX_FLAGS_LIST
   	 NATIVE_COMMAND "${OPOLYGLOT_LIB_CXX_FLAGS}")

	if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
		set_property(SOURCE
			"${CMAKE_CURRENT_SOURCE_DIR}/src/LibOPolyglot.cpp"
			APPEND PROPERTY INCLUDE_DIRECTORIES
			"${BERGAMOT_INCLUDE_DIRS}"
			)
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

		if(NOT BUILD_FOR_WINDOWS)
		    set_property(SOURCE
        		"${CMAKE_CURRENT_SOURCE_DIR}/src/LibOPolyglot.cpp"
    	    	APPEND PROPERTY COMPILE_OPTIONS -fPIC
			    )
		endif()
	endif()


	target_link_directories(opolyglot PRIVATE
			${BERGAMOT_LIBRARY_DIRS}
			${DEPS_LIBRARY_DIRS}
		)

	target_link_libraries(opolyglot PRIVATE
			wxWidgets::wxWidgets
			${BERGAMOT_LIBRARIES}
			${DEPS_LIBRARIES}
		)

	target_link_options(opolyglot PRIVATE
			${BERGAMOT_LDFLAGS_OTHER}
			${DEPS_LDFLAGS_OTHER}
		)


	add_dependencies(opolyglot compile-po)
else()#if(NOT BUILD_DEPS)
	if(FLATPAK)
			message(STATUS "Generate flatpak/io.sourceforge.opolyglot.yaml")
			configure_file(
				"${CMAKE_CURRENT_SOURCE_DIR}/cmake/io.sourceforge.opolyglot.yaml.in"
				"${CMAKE_CURRENT_SOURCE_DIR}/flatpak/io.sourceforge.opolyglot.yaml"
				@ONLY
				)
			return()
	elseif(SNAP)
		message(STATUS "Generate snap/snapcraft.yaml")
		execute_process(
				COMMAND git branch --show-current
				WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
				OUTPUT_VARIABLE GIT_BRANCH
				OUTPUT_STRIP_TRAILING_WHITESPACE
				RESULT_VARIABLE GIT_RESULT
				)

		if(NOT GIT_RESULT EQUAL 0)
			message(FATAL_ERROR "Could not determine the Git branch")
		endif()

		message(STATUS "Current branch: ${GIT_BRANCH}")
		configure_file(
				"${CMAKE_CURRENT_SOURCE_DIR}/cmake/snapcraft.yaml.in"
				"${CMAKE_CURRENT_SOURCE_DIR}/snap/snapcraft.yaml"
				@ONLY
				)
		return()
	endif()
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

		set(TOOLCHAIN_FILE "${CMAKE_BINARY_DIR}/toolchain-mingw.cmake")

		set(CMAKE_INSTALL_PREFIX "${CMAKE_CURRENT_SOURCE_DIR}/build/mingw64")
		get_filename_component(CMAKE_INSTALL_PREFIX "${CMAKE_INSTALL_PREFIX}" ABSOLUTE)
	
		file(GENERATE
			OUTPUT "${TOOLCHAIN_FILE}"
			CONTENT "
			get_filename_component(MINGW_ROOT \"${CMAKE_INSTALL_PREFIX}\" REALPATH)

			set(CMAKE_SYSTEM_NAME Windows)
			set(CMAKE_C_COMPILER   x86_64-w64-mingw32-gcc)
			set(CMAKE_CXX_COMPILER x86_64-w64-mingw32-g++)
			set(CMAKE_RC_COMPILER  x86_64-w64-mingw32-windres)

			set(CMAKE_FIND_ROOT_PATH \"\${CMAKE_INSTALL_PREFIX}\" \"/usr/x86_64-w64-mingw32\")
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

		set(CMAKE_INSTALL_PREFIX "${CMAKE_SOURCE_DIR}/build/linux")
		get_filename_component(CMAKE_INSTALL_PREFIX "${CMAKE_INSTALL_PREFIX}" ABSOLUTE)
		set(CMAKE_FIND_ROOT_PATH
			"${CMAKE_INSTALL_PREFIX}"
		  	)
		set(PDFIUM_FILE "pdfium-linux-x64.tgz")
		set(PDFIUM_URL "${PDFIUM_URL_LINUX}")
		set(PDFIUM_SHA	"SHA256=${PDFIUM_SHA256_LINUX}")
	endif()

	message(STATUS "Cmake Install prefix: ${CMAKE_INSTALL_PREFIX}")
	message(STATUS "Cmake prefix patch: ${CMAKE_PREFIX_PATH}")
	cmake_host_system_information(RESULT NUMBER_JOBS QUERY NUMBER_OF_LOGICAL_CORES)


	if(POLICY CMP0135)
		cmake_policy(SET CMP0135 NEW)
	endif()

	include(ExternalProject)


	ExternalProject_Add(
		zlib
		URL				${ZLIB_URL}
		URL_HASH		"SHA256=${ZLIB_SHA256}"
		CMAKE_ARGS     
		$<$<BOOL:${BUILD_FOR_WINDOWS}>:-DCMAKE_TOOLCHAIN_FILE=${TOOLCHAIN_FILE}>
		-DCMAKE_PREFIX_PATH=${CMAKE_INSTALL_PREFIX}
		-DCMAKE_INSTALL_PREFIX=${CMAKE_INSTALL_PREFIX}
		)


#	if(BUILD_FOR_WINDOWS)
#		message(STATUS "PCRE2 build for windows")
#		set(PCRE_CFLAGS "$ENV{CFLAGS}")
#		set(PCRE_HOST	"--host=x86_64-w64-mingw32")
#		ExternalProject_Add(
#			pcre2
#			URL			${PCRE2_URL}
#			URL_HASH	"SHA256=${PCRE2_SHA256}"
#			DEPENDS	zlib	
#			BUILD_IN_SOURCE TRUE
#			DOWNLOAD_EXTRACT_TIMESTAMP FALSE
#			CONFIGURE_COMMAND
#			${CMAKE_COMMAND} -E env "CFLAGS=${PCRE_CFLAGS}"
#			/bin/sh -c
#			"./configure --prefix=${CMAKE_INSTALL_PREFIX} ${PCRE_HOST} --build=x86_64-linux-gnu"
#			USES_TERMINAL_CONFIGURE TRUE
#			BUILD_COMMAND make -j${NUMBER_JOBS}
#			INSTALL_COMMAND make install
#			)
#	else()
#		message(STATUS "PCRE2 build linux")
#		ExternalProject_Add(
#			pcre2
#			URL			${PCRE2_URL}
#			URL_HASH	"SHA256=${PCRE2_SHA256}"
#			BUILD_IN_SOURCE TRUE
#			DEPENDS	zlib	
#			CMAKE_ARGS     
#			-DCMAKE_PREFIX_PATH=${CMAKE_INSTALL_PREFIX}
#			-DCMAKE_INSTALL_PREFIX=${CMAKE_INSTALL_PREFIX}
#			-DCMAKE_POSITION_INDEPENDENT_CODE=ON
#			-DCMAKE_BUILD_TYPE=Release
#			-DPCRE2_BUILD_PCRE2GREP=OFF
#			-DPCRE2_BUILD_TESTS=OFF
#			)
#	endif()
	if(BUILD_FOR_WINDOWS)
		set(PCRE2_ARGS "-DCMAKE_TOOLCHAIN_FILE=${TOOLCHAIN_FILE}")
	else()
		set(PCRE2_ARGS "-DCMAKE_POSITION_INDEPENDENT_CODE=ON")
	endif()

	ExternalProject_Add(
			pcre2
			URL			${PCRE2_URL}
			URL_HASH	"SHA256=${PCRE2_SHA256}"
			DEPENDS	zlib	
			CMAKE_ARGS     
				${PCRE2_ARGS}
#$<$<BOOL:${BUILD_FOR_WINDOWS}>:-DCMAKE_TOOLCHAIN_FILE=${TOOLCHAIN_FILE}>
				-DCMAKE_PREFIX_PATH=${CMAKE_INSTALL_PREFIX}
				-DCMAKE_INSTALL_PREFIX=${CMAKE_INSTALL_PREFIX}
				-DCMAKE_POSITION_INDEPENDENT_CODE=ON
				-DCMAKE_BUILD_TYPE=Release
				-DPCRE2_BUILD_PCRE2GREP=OFF
				-DBUILD_SHARED_LIBS=ON
				-DPCRE2_BUILD_TESTS=OFF
			)
	ExternalProject_Add(
		libjpeg-turbo
		URL			${JPEGTURBO_URL}
		URL_HASH	"SHA256=${JPEGTURBO_SHA256}"
		CMAKE_ARGS
		$<$<BOOL:${BUILD_FOR_WINDOWS}>:-DCMAKE_TOOLCHAIN_FILE=${TOOLCHAIN_FILE}>
		-DCMAKE_PREFIX_PATH=${CMAKE_INSTALL_PREFIX}
		-DCMAKE_SYSTEM_PROCESSOR=x86_64 
		-DCMAKE_INSTALL_PREFIX=${CMAKE_INSTALL_PREFIX}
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
		URL			${JBIGKIT_URL}
		URL_HASH	"SHA256=${JBIGKIT_SHA256}"
		#URL				https://www.cl.cam.ac.uk/~mgk25/jbigkit/download/jbigkit-2.2.tar.gz
		BUILD_IN_SOURCE TRUE
		CONFIGURE_COMMAND ""
		BUILD_COMMAND 
		${JBIGKIT_ENV}
		make -C ./libjbig ${JBIGKIT_MAKE}
		INSTALL_COMMAND sh -c "cp ./libjbig/*.h ${CMAKE_INSTALL_PREFIX}/include/ && cp ./libjbig/*.a ${CMAKE_INSTALL_PREFIX}/lib/"
		BUILD_BYPRODUCTS ${CMAKE_INSTALL_PREFIX}/lib/libjbig.a
		)

	ExternalProject_Add(
		libtiff
		URL			${LIBTIFF_URL}
		URL_HASH	"SHA256=${LIBTIFF_SHA256}"
		BUILD_IN_SOURCE	TRUE
		DEPENDS			zlib jbigkit libjpeg-turbo
		CMAKE_ARGS
		$<$<BOOL:${BUILD_FOR_WINDOWS}>:-DCMAKE_TOOLCHAIN_FILE=${TOOLCHAIN_FILE}>
		-DCMAKE_PREFIX_PATH=${CMAKE_INSTALL_PREFIX}
		-DCMAKE_BUILD_TYPE=Release
		-DCMAKE_INSTALL_PREFIX=${CMAKE_INSTALL_PREFIX}
		-DCMAKE_INSTALL_LIBDIR=lib
		-DCMAKE_C_FLAGS=-I${CMAKE_INSTALL_PREFIX}/include
		-DCMAKE_EXE_LINKER_FLAGS=-L${CMAKE_INSTALL_PREFIX}/lib
		-DCMAKE_SHARED_LINKER_FLAGS=-L${CMAKE_INSTALL_PREFIX}/lib
		-Dtiff-deprecated=OFF
		)

	ExternalProject_Add(
		libpng
		URL			${LIBPNG_URL}
		URL_HASH	"SHA256=${LIBPNG_SHA256}"
		BUILD_IN_SOURCE	TRUE
		DEPENDS			zlib
		CMAKE_ARGS
		$<$<BOOL:${BUILD_FOR_WINDOWS}>:-DCMAKE_TOOLCHAIN_FILE=${TOOLCHAIN_FILE}>
		-DCMAKE_PREFIX_PATH=${CMAKE_INSTALL_PREFIX}
		-DZLIB_ROOT=${CMAKE_INSTALL_PREFIX}
		-DCMAKE_INSTALL_PREFIX=${CMAKE_INSTALL_PREFIX}
		)

	if(BUILD_FOR_WINDOWS)
		set(OPENSSL_TARGET mingw64)
		set(OPENSSL_CROSS_ARGS
			"--cross-compile-prefix=x86_64-w64-mingw32-"
	   		)
		set(OPENSSL_BYPRODUCTS
			"${CMAKE_INSTALL_PREFIX}/lib/libssl.dll"
			"${CMAKE_INSTALL_PREFIX}/lib/libcrypto.dll"
	   		)
	else()
		set(OPENSSL_TARGET linux-x86_64)
		set(OPENSSL_CROSS_ARGS)
		set(OPENSSL_BYPRODUCTS
			"${CMAKE_INSTALL_PREFIX}/lib/libssl.so"
			"${CMAKE_INSTALL_PREFIX}/lib/libcrypto.so"
	   		)
	endif()
	ExternalProject_Add(
		openssl
		URL			${OPENSSL_URL}
		URL_HASH	"SHA256=${OPENSSL_SHA256}"
		DEPENDS			zlib
		BUILD_IN_SOURCE TRUE
	  	CONFIGURE_COMMAND ./Configure 
			${OPENSSL_TARGET}
    		--prefix=${CMAKE_INSTALL_PREFIX}
    		--openssldir=${CMAKE_INSTALL_PREFIX}
	    	shared
			zlib
			--with-zlib-include=${CMAKE_INSTALL_PREFIX}/include
			--with-zlib-lib=${CMAKE_INSTALL_PREFIX}/lib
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
		set(LIBPSL_CONFIGURE_ARGS
				"--build=x86_64-linux-gnu")
	endif()
	ExternalProject_Add(
		libpsl
		GIT_REPOSITORY	https://github.com/rockdaboot/libpsl
		GIT_TAG			${LIBPSL_VERSION}
		BUILD_IN_SOURCE	TRUE
		DOWNLOAD_EXTRACT_TIMESTAMP FALSE
		CONFIGURE_COMMAND 
			${CMAKE_COMMAND} -E env "CFLAGS=${PKG_CFLAGS}"
			/bin/sh -c
	        "./autogen.sh && ./configure ${LIBPSL_CONFIGURE_ARGS} --prefix=${CMAKE_INSTALL_PREFIX} --enable-static --disable-shared --disable-idn --disable-runtime --enable-builtin"		
		USES_TERMINAL_CONFIGURE TRUE
		BUILD_COMMAND make -j${NUMBER_JOBS}
		INSTALL_COMMAND	make install
		BUILD_BYPRODUCTS ${CMAKE_INSTALL_PREFIX}/lib/libpsl.a
		)

	ExternalProject_Add(
			curl
			URL				${CURL_URL}
			URL_HASH		"SHA256=${CURL_SHA256}"
			BUILD_IN_SOURCE	TRUE
			DEPENDS			openssl libpsl
			CMAKE_ARGS
				$<$<BOOL:${BUILD_FOR_WINDOWS}>:-DCMAKE_TOOLCHAIN_FILE=${TOOLCHAIN_FILE}>
				-DCMAKE_PREFIX_PATH=${CMAKE_INSTALL_PREFIX}
				-DCMAKE_INSTALL_PREFIX=${CMAKE_INSTALL_PREFIX} 
				-DCMAKE_INSTALL_LIBDIR=lib 
				-DBUILD_SHARED_LIBS=ON 
				-DCURL_USE_MBEDTLS=OFF 
				-DCURL_USE_OPENSSL=ON
				-DCURL_LIBCURL_VERSIONED_SYMBOLS=ON
			)

	if(BUILD_FOR_WINDOWS)
		set(WXWIDGETS_DEPS	zlib libpng libtiff libjpeg-turbo pcre2)
		set(WXWIDGETS_CONFIG "--host=x86_64-w64-mingw32 PKG_CONFIG_PATH=${CMAKE_INSTALL_PREFIX} PKG_CONFIG_LIBDIR=${CMAKE_INSTALL_PREFIX}/lib/pkgconfig")
	else()
		set(WXWIDGETS_DEPS	zlib libpng libtiff libjpeg-turbo pcre2)
		set(WXWIDGETS_CONFIG "--build=x86_64-linux-gnu --without-wayland --enable-utf8")
	endif()
	message(STATUS "Dependencies wxWidgets: ${WXWIDGETS_DEPS}")
	ExternalProject_Add(
			wxwidgets
			URL				${WXWIDGETS_URL}
			URL_HASH		"SHA256=${WXWIDGETS_SHA256}"
			BUILD_IN_SOURCE	TRUE
			DEPENDS			zlib libpng libtiff libjpeg-turbo pcre2
			CONFIGURE_COMMAND
				/bin/sh -c
				"./autogen.sh && ./configure --prefix=${CMAKE_INSTALL_PREFIX} ${WXWIDGETS_CONFIG} --enable-monolithic --without-opengl "
			USES_TERMINAL_CONFIGURE TRUE
			BUILD_COMMAND make -j${NUMBER_JOBS}
			INSTALL_COMMAND make install
			)

	if(BUILD_FOR_WINDOWS)
		set(LEPTONICA_DEPS zlib libtiff libpng)
	elseif(FLATPAK)
		set(LEPTONICA_DEPS "")
	else()
		set(LEPTONICA_DEPS zlib libtiff libpng)
	endif()
	ExternalProject_Add(
			leptonica
			URL				${LEPTONICA_URL}
			URL_HASH		"SHA256=${LEPTONICA_SHA256}"
			DEPENDS			zlib libtiff libpng
			CMAKE_ARGS
				$<$<BOOL:${BUILD_FOR_WINDOWS}>:-DCMAKE_TOOLCHAIN_FILE=${TOOLCHAIN_FILE}>
				-DCMAKE_PREFIX_PATH=${CMAKE_INSTALL_PREFIX}
				-DCMAKE_INSTALL_PREFIX=${CMAKE_INSTALL_PREFIX} 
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
				"${CMAKE_INSTALL_PREFIX}/lib/pkgconfig/lept_Release.pc"
				"${CMAKE_INSTALL_PREFIX}/lib/pkgconfig/lept.pc"
				DEPENDEES install
				COMMENT "Renaming lept_Release.pc to lept.pc"
				)
	endif()

	if(BUILD_FOR_WINDOWS)
		set(TESSERACT_HOST "--host=x86_64-w64-mingw32")
		set(TESSERACT_LIBS "LEPTONICA_CFLAGS=\"-I${CMAKE_INSTALL_PREFIX}/include/leptonica\" LEPTONICA_LIBS=\"-L${CMAKE_INSTALL_PREFIX}/lib -lleptonica.dll\"")
	else()
		set(TESSERACT_HOST "")
		set(TESSERACT_LIBS "LEPTONICA_CFLAGS=\"-I${CMAKE_INSTALL_PREFIX}/include/leptonica\" LEPTONICA_LIBS=\"-L${CMAKE_INSTALL_PREFIX}/lib -lleptonica\"")
	endif()
	set(TRACE_FILE "${CMAKE_BINARY_DIR}/cmake-trace.log")
	set(TESSERACT_SOURCE_DIR
    "${CMAKE_BINARY_DIR}/tesseract-prefix/src/tesseract")
	ExternalProject_Add(
			tesseract
			URL				${TESSERACT_URL}
			URL_HASH		"SHA256=${TESSERACT_SHA256}"
			DEPENDS			leptonica
			PATCH_COMMAND
			    sed -i
		    	"s/set(LIB_Ws2_32 Ws2_32)/set(LIB_Ws2_32 ws2_32)/"
				<SOURCE_DIR>/CMakeLists.txt
			CMAKE_ARGS
				$<$<BOOL:${BUILD_FOR_WINDOWS}>:-DCMAKE_TOOLCHAIN_FILE=${TOOLCHAIN_FILE}>
				-DCMAKE_PREFIX_PATH=${CMAKE_INSTALL_PREFIX}
				-DCMAKE_INSTALL_PREFIX=${CMAKE_INSTALL_PREFIX}
				-DCMAKE_BUILD_TYPE=Release
				-DCMAKE_SYSTEM_PROCESSOR=x86_64
				-DDISABLE_CURL=ON
				-DBUILD_SHARED_LIBS=ON
				-DBUILD_TRAINING_TOOLS=OFF
				-DHAVE_AVX=OFF
				-DHAVE_AVX2=OFF
				-DHAVE_AVX512F=OFF
				-DHAVE_AVX512VNNI=OFF
				-DLeptonica_DIR="${CMAKE_INSTALL_PREFIX}"
				-DLEPT_TIFF_RESULT:STRING=0
				"--trace-source=${TESSERACT_SOURCE_DIR}/cmake/CheckFunctions.cmake"
				--trace-redirect=${TRACE_FILE}
				--debug-find-pkg=Leptonica
				--trace-expand
			BUILD_COMMAND
		        "${CMAKE_COMMAND}"
		        "-DBUILD_BINARY_DIR=<BINARY_DIR>"
        		"-DTRACE_FILE=${TRACE_FILE}"
		        "-DCONFIG=${CMAKE_BUILD_TYPE}"

		        -P "${CMAKE_SOURCE_DIR}/cmake/BuildAndLogError.cmake"
		    LOG_BUILD ON
		    LOG_OUTPUT_ON_FAILURE ON

			)

	ExternalProject_Add(
			openblas
			URL				${OPENBLAS_URL}
			URL_HASH		"SHA256=${OPENBLAS_SHA256}"
			CMAKE_ARGS
			$<$<BOOL:${BUILD_FOR_WINDOWS}>:-DCMAKE_TOOLCHAIN_FILE=${TOOLCHAIN_FILE}>
			-DCMAKE_PREFIX_PATH=${CMAKE_INSTALL_PREFIX}
			-DCMAKE_INSTALL_PREFIX=${CMAKE_INSTALL_PREFIX}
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
		set(BERGAMOT_DEPS openblas pcre2)
		set(BERGAMOT_PATH
			"${CMAKE_CURRENT_SOURCE_DIR}/patch/translations.mingw.patch")
		set(BERGAMOT_LIBS "-lmarian.dll -lbergamot-translator-source.dll")
	else()
		set(BERGAMOT_DEPS openblas pcre2)
		set(BERGAMOT_PATH
				"${CMAKE_CURRENT_SOURCE_DIR}/patch/translations.patch")
		set(BERGAMOT_LIBS "-lmarian -lbergamot-translator-source")
	endif()
	message(STATUS "Dependencies bergamot: ${BERGAMOT_DEPS}")
	ExternalProject_Add(
			bergamot
			GIT_REPOSITORY	https://github.com/mozilla/translations/
			GIT_TAG			${BERGAMOT_VERSION}
			DEPENDS 		${BERGAMOT_DEPS}
			BUILD_IN_SOURCE	TRUE
			PATCH_COMMAND
				/bin/sh -c
				" echo \"${BERGAMOT_PATH}\" && git apply ${BERGAMOT_PATH}"
			USES_TERMINAL_CONFIGURE TRUE
			LIST_SEPARATOR	"|"
			CMAKE_ARGS
				$<$<BOOL:${BUILD_FOR_WINDOWS}>:-DCMAKE_TOOLCHAIN_FILE=${TOOLCHAIN_FILE}>
				-DCMAKE_PREFIX_PATH=${CMAKE_INSTALL_PREFIX}
				-DCMAKE_INSTALL_PREFIX=${CMAKE_INSTALL_PREFIX}
				-DSSPLIT_USE_INTERNAL_PCRE2=OFF
				-DCOMPILE_LIBRARY_ONLY=ON 
				-DCMAKE_SYSTEM_PROCESSOR=x86_64 
				-DBUILD_ARCH=core2 
				-DUSE_THREAD=ON 
				-DCMAKE_BUILD_TYPE=Release 
				-DCMAKE_INCLUDE_PATH=${CMAKE_INSTALL_PREFIX}/include/openblas|${CMAKE_INSTALL_PREFIX}/include
				$<$<BOOL:${BUILD_FOR_WINDOWS}>:
				-DPCRE2_INCLUDE_DIRS=${CMAKE_INSTALL_PREFIX}/include
				-DPCRE2_LIBRARIES=${CMAKE_INSTALL_PREFIX}/lib/libpcre2-8.a
				-DPCRE2_FOUND=TRUE
				>
				"-DCMAKE_EXE_LINKER_FLAGS:STRING=-static-libstdc++ -static-libgcc"
				INSTALL_COMMAND ""
			)
	ExternalProject_Add_Step(bergamot copy_inference
			COMMAND
			"${CMAKE_COMMAND}" -E copy_directory
			"<SOURCE_DIR>/inference"
			"${CMAKE_INSTALL_PREFIX}/include/inference"

			DEPENDEES
			patch

			DEPENDERS
			configure

			WORKING_DIRECTORY
			<SOURCE_DIR>

			COMMENT
			"Copying Bergamot inference directory to ${CMAKE_INSTALL_PREFIX}/include/inference"
			)
	if(BUILD_FOR_WINDOWS)
		ExternalProject_Add_Step(bergamot copy_outputs
			COMMAND "${CMAKE_COMMAND}" -E make_directory
			"${CMAKE_INSTALL_PREFIX}/bin"
			COMMAND "${CMAKE_COMMAND}" -E make_directory
			"${CMAKE_INSTALL_PREFIX}/lib"

			COMMAND "${CMAKE_COMMAND}" -E copy_if_different
			"<SOURCE_DIR>/inference/marian-fork/src/libmarian.dll"
			"${CMAKE_INSTALL_PREFIX}/bin/libmarian.dll"

			COMMAND "${CMAKE_COMMAND}" -E copy_if_different
			"<SOURCE_DIR>/inference/src/translator/libbergamot-translator-source.dll"
			"${CMAKE_INSTALL_PREFIX}/bin/libbergamot-translator-source.dll"

			COMMAND "${CMAKE_COMMAND}" -E copy_if_different
			"<SOURCE_DIR>/libmarian.dll.a"
			"${CMAKE_INSTALL_PREFIX}/lib/libmarian.dll.a"

			COMMAND "${CMAKE_COMMAND}" -E copy_if_different
			"<SOURCE_DIR>/inference/src/translator/libbergamot-translator-source.dll.a"
			"${CMAKE_INSTALL_PREFIX}/lib/libbergamot-translator-source.dll.a"

			DEPENDEES build
			DEPENDERS install
			WORKING_DIRECTORY <SOURCE_DIR>
			COMMENT "Copying Bergamot Windows libraries"
			)
	else()
		ExternalProject_Add_Step(bergamot copy_outputs
			COMMAND "${CMAKE_COMMAND}" -E make_directory
			"${CMAKE_INSTALL_PREFIX}/lib"

			COMMAND "${CMAKE_COMMAND}" -E copy_if_different
			"<SOURCE_DIR>/libmarian.so"
			"${CMAKE_INSTALL_PREFIX}/lib/libmarian.so"

			COMMAND "${CMAKE_COMMAND}" -E copy_if_different
			"<SOURCE_DIR>/inference/src/translator/libbergamot-translator-source.so"
			"${CMAKE_INSTALL_PREFIX}/lib/libbergamot-translator-source.so"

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
			-C "${CMAKE_INSTALL_PREFIX}"
		INSTALL_COMMAND ""
		)


	message(STATUS "CMAKE_INSTALL_LIBDIR: ${CMAKE_INSTALL_LIBDIR}")
	configure_file(
		cmake/bergamot.pc.in
		bergamot.pc
		@ONLY
		)


	ExternalProject_Add_Step(bergamot copy_bergamot_pc
		COMMAND "${CMAKE_COMMAND}" -E copy_if_different
				"${CMAKE_CURRENT_BINARY_DIR}/bergamot.pc"
				"${CMAKE_INSTALL_PREFIX}/lib/pkgconfig"
		DEPENDEES build
		DEPENDERS install
		WORKING_DIRECTORY <SOURCE_DIR>
		COMMENT "Copying pc file bergamot"
		)

	if(BUILD_FOR_WINDOWS)
		set(PDFIUM_LIBDIR "\$\{prefix\}/bin")
	else()
		set(PDFIUM_LIBDIR "\$\{prefix\}/lib")
	endif()

	configure_file(
		cmake/pdfium.pc.in
		pdfium.pc
		@ONLY
		)



	ExternalProject_Add_Step(pdfium_prebuilt copy_pdfium_pc
		COMMAND "${CMAKE_COMMAND}" -E copy_if_different
				"${CMAKE_CURRENT_BINARY_DIR}/pdfium.pc"
				"${CMAKE_INSTALL_PREFIX}/lib/pkgconfig"
		DEPENDEES build
		DEPENDERS install
		WORKING_DIRECTORY <SOURCE_DIR>
		COMMENT "Copying pc file pdfium"
		)


	if(BUILD_FOR_WINDOWS)
		add_custom_target(build_deps
    		DEPENDS tesseract zlib pcre2 jbigkit libjpeg-turbo libtiff libpng openssl libpsl curl wxwidgets leptonica openblas bergamot pdfium_prebuilt 
			)
	else()
		add_custom_target(build_deps
    		DEPENDS tesseract zlib pcre2 jbigkit libjpeg-turbo libtiff libpng openssl libpsl curl wxwidgets leptonica openblas bergamot pdfium_prebuilt 
			)
	endif()
endif()

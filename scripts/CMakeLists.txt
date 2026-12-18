cmake_minimum_required(VERSION 3.20)
project(BuildLibrary LANGUAGES C CXX)

option(BUILD_FOR_WINDOWS "Build libraries for Windows using the MinGW‑64 toolchain" OFF)

if(BUILD_FOR_WINDOWS)
	message(STATUS "Build for Windows")
#set(CMAKE_FIND_LIBRARY_SUFFIXES ".dll.a" ".a" ".lib")
	file(MAKE_DIRECTORY
			${CMAKE_CURRENT_SOURCE_DIR}/../build/mingw64/bin
			${CMAKE_CURRENT_SOURCE_DIR}/../build/mingw64/lib
			${CMAKE_CURRENT_SOURCE_DIR}/../build/mingw64/include
			${CMAKE_CURRENT_SOURCE_DIR}/../build/mingw64/lib/pkgconfig
		)

	set(MY_PREFIX	"${CMAKE_CURRENT_SOURCE_DIR}/../build/mingw64")
	get_filename_component(MY_PREFIX "${MY_PREFIX}" ABSOLUTE)
	set(MINGW_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../build/mingw64")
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

			set(CMAKE_FIND_ROOT_PATH \"\${MINGW_ROOT}\" \"/usr/x86_64-w64-mingw32\")
			set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
			set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
			set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
			"
			NEWLINE_STYLE UNIX
		)
	set(_jbigkit_env_cmd
        ${CMAKE_COMMAND} -E env
            CC=x86_64-w64-mingw32-gcc
            AR=x86_64-w64-mingw32-ar
            RANLIB=x86_64-w64-mingw32-ranlib)
	set(_jbigkit_make "CC=x86_64-w64-mingw32-gcc")
#set(_jbigkit_make "CC=x86_64-w64-mingw32-gcc AR=x86_64-w64-mingw32-ar RANLIB=x86_64-w64-mingw32-ranlib")
	set(OPENSSL_TARGET mingw64)
    set(OPENSSL_CROSS_ARGS
        "--cross-compile-prefix=x86_64-w64-mingw32-"
    )
	set(OPENSSL_BYPRODUCTS
        "${MY_PREFIX}/lib/libssl.dll"
        "${MY_PREFIX}/lib/libcrypto.dll"
    )
	set(LIBPSL_CONFIGURE_ARGS
			"--host=x86_64-w64-mingw32")

	set(BERGAMOT_PATH
			"${CMAKE_CURRENT_SOURCE_DIR}/../patch/translations.mingw.patch")
	set(PDFIUM_FILE "pdfium-win-x64.tgz")
	set(PDFIUM_SHA	"SHA256=6b24b1d1247e2471ef90042546ec8500bffc3d6948b03c367bc148e87dd45489")
	set(_END_PREFIX_LIBRARY	".dll.a")
else()
	message(STATUS "Build for Linux")
	file(MAKE_DIRECTORY
			${CMAKE_CURRENT_SOURCE_DIR}/../build/linux/bin
			${CMAKE_CURRENT_SOURCE_DIR}/../build/linux/lib
			${CMAKE_CURRENT_SOURCE_DIR}/../build/linux/include
			${CMAKE_CURRENT_SOURCE_DIR}/../build/linux/lib/pkgconfig
		)

	set(PKG_CFLAGS "$ENV{CFLAGS} -fPIC")
	string(STRIP "${PKG_CFLAGS}" PKG_CFLAGS)

	set(MY_PREFIX	"${CMAKE_CURRENT_SOURCE_DIR}/../build/linux")
	get_filename_component(MY_PREFIX "${MY_PREFIX}" ABSOLUTE)
	set(CMAKE_FIND_ROOT_PATH
    "${MY_PREFIX}"
	)
	set(_jbigkit_env_cmd ${CMAKE_COMMAND} -E env)
	set(_jbigkit_make "")
	set(OPENSSL_TARGET linux-x86_64)
    set(OPENSSL_CROSS_ARGS)
	set(OPENSSL_BYPRODUCTS
        "${MY_PREFIX}/lib/libssl.so"
        "${MY_PREFIX}/lib/libcrypto.so"
    )
	set(LIBPSL_CONFIGURE_ARGS)
	set(BERGAMOT_PATH
			"${CMAKE_CURRENT_SOURCE_DIR}/../patch/translations.patch")
	set(PDFIUM_FILE "pdfium-linux-x64.tgz")
	set(PDFIUM_SHA	"SHA256=d9a0530e58ba813240eb699ad47c1c699e4dd6f967941b4a76ca1e9e61f38d89")
	set(_END_PREFIX_LIBRARY	".so")
endif()

get_filename_component(PKG_DIR "${MY_PREFIX}/lib/pkgconfig" ABSOLUTE)
set(ENV{PKG_CONFIG_PATH} "${PKG_DIR}:$ENV{PKG_CONFIG_PATH}")
cmake_host_system_information(RESULT NUMBER_JOBS QUERY NUMBER_OF_LOGICAL_CORES)

#message(STATUS "Library architecture: ${CMAKE_LIBRARY_ARCHITECTURE}")
#message(STATUS "C++ implicit library dirs: ${CMAKE_CXX_IMPLICIT_LINK_DIRECTORIES}")

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

include(ExternalProject)

ExternalProject_Add(
  zlib
  GIT_REPOSITORY https://github.com/madler/zlib.git
  GIT_TAG        v1.3.2
  CMAKE_ARGS     
	$<$<BOOL:${BUILD_FOR_WINDOWS}>:-DCMAKE_TOOLCHAIN_FILE=${TOOLCHAIN_FILE}>
	-DCMAKE_PREFIX_PATH=${MY_PREFIX}
  	-DCMAKE_INSTALL_PREFIX=${MY_PREFIX}
)


ExternalProject_Add(
  pcre2
  GIT_REPOSITORY https://github.com/PCRE2Project/pcre2.git
  GIT_TAG        pcre2-10.50
  GIT_SHALLOW    TRUE
  UPDATE_DISCONNECTED TRUE
  DEPENDS	zlib	
  CMAKE_ARGS     
	$<$<BOOL:${BUILD_FOR_WINDOWS}>:-DCMAKE_TOOLCHAIN_FILE=${TOOLCHAIN_FILE}>
	-DCMAKE_PREFIX_PATH=${MY_PREFIX}
  	-DCMAKE_INSTALL_PREFIX=${MY_PREFIX}
#-DCMAKE_C_FLAGS=${PCRE2_CFLAGS}
	-DCMAKE_POSITION_INDEPENDENT_CODE=ON
    -DCMAKE_BUILD_TYPE=Release
    -DPCRE2_BUILD_PCRE2GREP=OFF
    -DPCRE2_BUILD_TESTS=OFF
)

ExternalProject_Add(
	libjpeg-turbo
	GIT_REPOSITORY	https://github.com/libjpeg-turbo/libjpeg-turbo.git
	GIT_TAG			3.2.2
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

ExternalProject_Add(
	jbigkit
#GIT_REPOSITORY	https://www.cl.cam.ac.uk/~mgk25/git/jbigkit
#GIT_TAG			v2.2
	URL				https://www.cl.cam.ac.uk/~mgk25/jbigkit/download/jbigkit-2.2.tar.gz
	BUILD_IN_SOURCE TRUE
  	CONFIGURE_COMMAND ""
	BUILD_COMMAND 
		${_jbigkit_env_cmd}
		make -C ./libjbig ${_jbigkit_make}
	INSTALL_COMMAND sh -c "cp ./libjbig/*.h ${MY_PREFIX}/include/ && cp ./libjbig/*.a ${MY_PREFIX}/lib/"
	BUILD_BYPRODUCTS ${MY_PREFIX}/lib/libjbig.a
)

ExternalProject_Add(
	libtiff
	GIT_REPOSITORY	https://gitlab.com/libtiff/libtiff.git
	GIT_TAG			v4.7.2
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
	GIT_TAG			v1.6.59
	DEPENDS			zlib
	CMAKE_ARGS
		$<$<BOOL:${BUILD_FOR_WINDOWS}>:-DCMAKE_TOOLCHAIN_FILE=${TOOLCHAIN_FILE}>
		-DCMAKE_PREFIX_PATH=${MY_PREFIX}
		-DZLIB_ROOT=${MY_PREFIX}
		-DCMAKE_INSTALL_PREFIX=${MY_PREFIX}
)

ExternalProject_Add(
	openssl
	GIT_REPOSITORY	https://github.com/openssl/openssl.git
	GIT_TAG			openssl-3.6.5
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

ExternalProject_Add(
	libpsl
#URL			https://github.com/rockdaboot/libpsl/releases/download/0.23.3/libpsl-0.23.3.tar.gz
#BUILD_IN_SOURCE TRUE
	GIT_REPOSITORY	https://github.com/rockdaboot/libpsl
	GIT_TAG			0.23.3
	BUILD_IN_SOURCE	TRUE
	CONFIGURE_COMMAND 
		${CMAKE_COMMAND} -E env "CFLAGS=${PKG_CFLAGS}"
		/bin/sh -c
        "<SOURCE_DIR>/autogen.sh && <SOURCE_DIR>/configure ${LIBPSL_CONFIGURE_ARGS} --build=x86_64-linux-gnu --prefix=${MY_PREFIX} --enable-static --disable-shared --disable-idn --disable-runtime --enable-builtin"		
	BUILD_COMMAND make -j${NUMBER_JOBS}
	INSTALL_COMMAND	make install
	BUILD_BYPRODUCTS ${MY_PREFIX}/lib/libpsl.a
)

ExternalProject_Add(
	curl
	GIT_REPOSITORY	https://github.com/curl/curl.git
	GIT_TAG			curl-8_24_0
	DEPENDS			openssl libpsl
	CMAKE_ARGS
		$<$<BOOL:${BUILD_FOR_WINDOWS}>:-DCMAKE_TOOLCHAIN_FILE=${TOOLCHAIN_FILE}>
		-DCMAKE_PREFIX_PATH=${MY_PREFIX}
		-DCMAKE_INSTALL_PREFIX=${MY_PREFIX} 
		-DCMAKE_INSTALL_LIBDIR=lib 
#-DOPENSSL_ROOT_DIR=${MY_PREFIX}
#-DOPENSSL_CRYPTO_LIBRARY=${MY_PREFIX}/lib/libcrypto${_END_PREFIX_LIBRARY}
#-DOPENSSL_SSL_LIBRARY=${MY_PREFIX}/lib/libssl${_END_PREFIX_LIBRARY}
   		-DBUILD_SHARED_LIBS=ON 
    	-DCURL_USE_MBEDTLS=OFF 
   		-DCURL_USE_OPENSSL=ON
)

ExternalProject_Add(
	wxwidgets
	GIT_REPOSITORY	https://github.com/wxWidgets/wxWidgets
	GIT_TAG			v3.4.0
	DEPENDS			zlib libpng libtiff libjpeg-turbo
	CMAKE_ARGS
		$<$<BOOL:${BUILD_FOR_WINDOWS}>:-DCMAKE_TOOLCHAIN_FILE=${TOOLCHAIN_FILE}>
		-DCMAKE_PREFIX_PATH=${MY_PREFIX}
		-DCMAKE_INSTALL_PREFIX=${MY_PREFIX} 
		-DwxUSE_MEDIACTRL=OFF 
		-DwxBUILD_MONOLITHIC=true
		-DCMAKE_INSTALL_LIBDIR=lib
		-DwxUSE_LIBSDL=OFF 
		-DwxUSE_SOUND=OFF 
		-DwxUSE_JOYSTICK=OFF
		-DwxUSE_WEBREQUEST=OFF
		-DwxUSE_OPENGL=OFF
		$<$<NOT:$<BOOL:${BUILD_FOR_WINDOWS}>>:-DwxUSE_WAYLAND=OFF>
		"-DCMAKE_EXE_LINKER_FLAGS:STRING=-static-libstdc++ -static-libgcc"
#-DCMAKE_EXE_LINKER_FLAGS="-static-libstdc++ -static-libgcc"
)

ExternalProject_Add(
	leptonica
	GIT_REPOSITORY	https://github.com/DanBloomberg/leptonica
	GIT_TAG			1.87.0
	DEPENDS			zlib libtiff libpng
	CMAKE_ARGS
		$<$<BOOL:${BUILD_FOR_WINDOWS}>:-DCMAKE_TOOLCHAIN_FILE=${TOOLCHAIN_FILE}>
		-DCMAKE_PREFIX_PATH=${MY_PREFIX}
		-DCMAKE_INSTALL_PREFIX=${MY_PREFIX} 
		-DCMAKE_INSTALL_LIBDIR=lib
#"-DZLIB_INCLUDE_DIR:PATH=${MY_PREFIX}/include"
#"-DZLIB_LIBRARY:FILEPATH=${MY_PREFIX}/lib/libz${_END_PREFIX_LIBRARY}"
		-DENABLE_GIF=OFF 
		-DENABLE_WEBP=OFF 
		-DENABLE_OPENJPEG=OFF
		-DBUILD_SHARED_LIBS=ON 
		-DSW_BUILD=OFF 
)

ExternalProject_Add(
	tesseract
	GIT_REPOSITORY	https://github.com/tesseract-ocr/tesseract
	GIT_TAG			5.5.5
	DEPENDS			leptonica
	CMAKE_ARGS
		$<$<BOOL:${BUILD_FOR_WINDOWS}>:-DCMAKE_TOOLCHAIN_FILE=${TOOLCHAIN_FILE}>
		-DCMAKE_PREFIX_PATH=${MY_PREFIX}
		-DCMAKE_INSTALL_PREFIX=${MY_PREFIX}
		-DHAVE_AVX=FALSE
		-DHAVE_AVX2=FALSE
		-DHAVE_AVX512F=FALSE
		-DHAVE_FMA=FALSE
		-DDISABLE_ARCHIVE=ON
		-DDISABLE_CURL=ON
		$<$<BOOL:${BUILD_FOR_WINDOWS}>:-DLEPT_TIFF_RESULT=0 -DGRAPHICS_DISABLED=ON -DSW_BUILD=OFF -DBUILD_TRAINING_TOOLS=OFF -DOPENMP_BUILD=OFF>
)

ExternalProject_Add(
	openblas
	GIT_REPOSITORY	https://github.com/OpenMathLib/OpenBLAS
	GIT_TAG			v0.3.34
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

ExternalProject_Add(
	bergamot
	GIT_REPOSITORY	https://github.com/mozilla/translations/
	GIT_TAG			69c16b73f5e907466799d79e14b8df2241479c41
	DEPENDS 		openblas pcre2
	BUILD_IN_SOURCE	TRUE
	PATCH_COMMAND
		git apply ${BERGAMOT_PATH}
	CMAKE_ARGS
		$<$<BOOL:${BUILD_FOR_WINDOWS}>:-DCMAKE_TOOLCHAIN_FILE=${TOOLCHAIN_FILE}>
		-DCMAKE_PREFIX_PATH=${MY_PREFIX}
		-DCMAKE_INSTALL_PREFIX=${MY_PREFIX}
		-DCOMPILE_LIBRARY_ONLY=ON 
		-DCMAKE_SYSTEM_PROCESSOR=x86_64 
		-DBUILD_ARCH=core2 
		-DUSE_THREAD=ON 
		-DCMAKE_BUILD_TYPE=Release 
#-DCMAKE_PREFIX_PATH=$(readlink -f ../../../linux) 
		-DCMAKE_INCLUDE_PATH=${MY_PREFIX}/include/openblas	
		"-DCMAKE_EXE_LINKER_FLAGS:STRING=-static-libstdc++ -static-libgcc"
	INSTALL_COMMAND
		${CMAKE_COMMAND} -E echo "Installing bergamot …"
		$<$<BOOL:${BUILD_FOR_WINDOWS}>:
		&& ${CMAKE_COMMAND} -E echo "for windows"
		&& ${CMAKE_COMMAND} -E copy
				"${CMAKE_CURRENT_BINARY_DIR}/inference/marian-fork/src/libmarian.dll"
				"${MY_PREFIX}/bin/libmarian.dll"
		&& ${CMAKE_COMMAND} -E copy
			"${CMAKE_CURRENT_BINARY_DIR}/inference/src/translator/libbergamot-translator-source.dll"
			"${MY_PREFIX}/bin/libbergamot-translator-source.dll"
		&& ${CMAKE_COMMAND} -E copy
			"${CMAKE_CURRENT_BINARY_DIR}/libmarian.dll.a"
			"${MY_PREFIX}/lib/libmarian.dll.a"
		&& ${CMAKE_COMMAND} -E copy
			"${CMAKE_CURRENT_BINARY_DIR}/inference/src/translator/libbergamot-translator-source.dll.a"
			"${MY_PREFIX}/lib/libbergamot-translator-source.dll.a">
		$<$<NOT:$<BOOL:${BUILD_FOR_WINDOWS}>>:
		&& ${CMAKE_COMMAND} -E echo "for linux"
		&& ${CMAKE_COMMAND} -E copy
               "${CMAKE_CURRENT_BINARY_DIR}/libmarian.so"
               "${MY_PREFIX}/lib/libmarian.so"
        && ${CMAKE_COMMAND} -E copy
               "${CMAKE_CURRENT_BINARY_DIR}/inference/src/translator/libbergamot-translator-source.so"
               "${MY_PREFIX}/lib/libbergamot-translator-source.so">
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

ExternalProject_Add(
		pdfium_prebuilt               # назва «зовнішнього» проєкту
    URL	   https://github.com/bblanchon/pdfium-binaries/releases/download/chromium%2F8206/${PDFIUM_FILE}
	URL_HASH	${PDFIUM_SHA}

    # Після успішного завантаження та розпакування
    # виконуємо власний скрипт розпакування.
	CONFIGURE_COMMAND ""          # немає конфігурування
	INSTALL_COMMAND ""            # не встановлюємо
	CONFIGURE_COMMAND   ${CMAKE_COMMAND} -E echo "skip configure"
    BUILD_COMMAND       ${CMAKE_COMMAND} -E echo "skip build"
    INSTALL_COMMAND     ${CMAKE_COMMAND} -E echo "skip install"

    # Розпакування архіву у потрібну директорію
	UPDATE_COMMAND ""
	PATCH_COMMAND ""
    # Таруємо архів у потрібну папку (../linux відносно
    # директора, в якій запущений CMake)
	SOURCE_SUBDIR ""               # не використовуємо піддиректорію
    DOWNLOAD_DIR "${CMAKE_BINARY_DIR}/_downloads"
    SOURCE_DIR "${CMAKE_BINARY_DIR}/_src/pdfium"
    BINARY_DIR "${CMAKE_BINARY_DIR}/_build/pdfium"

    # Крок розпакування (можна задати в BUILD_COMMAND,
    # бо він виконується після розвантаження)
    BUILD_COMMAND
		${CMAKE_COMMAND} -E echo "Unpack pdfium…"
        && tar xvf "${CMAKE_BINARY_DIR}/_downloads/${PDFIUM_FILE}"
            --strip-components=0
            -C "${MY_PREFIX}"
)

#!/bin/sh

echo "---------------------------------------------------------------------"
echo "---------------------------------------------------------------------"
echo "---------------------------------------------------------------------"

# Flag initialization (by default, collecting everything).
BUILD_LIBRARY=1
BUILD_CURL=1
BUILD_TESSERACT=1
BUILD_WXWIDGETS=1
BUILD_BERGAMOT=1
BUILD_OPENBLAS=1

# Command-line option handling.
while [ "$#" -gt 0 ]; do
    case "$1" in
        -help|--help)
            echo "Використання: $0 [ОПЦІЇ]"
            echo "Доступні опції:"
            echo "  -help          Показати цю довідку та вийти"
			echo "	-no-library	   Пропустити завантаження та збирання бібліотек(zlib,libtiff,libjpeg)"
            echo "  -no-curl       Пропустити завантаження та збирання curl"
            echo "  -no-tesseract  Пропустити завантаження та збирання tesseract"
            echo "  -no-wx		   Пропустити завантаження та збирання wxWidgets"
            echo "  -no-bergamot   Пропустити завантаження та збирання bergamot"
            echo "  -no-openblas   Пропустити завантаження та збирання openblas"
            exit 0
            ;;
		-no-library)
			BUILD_LIBRARY=0
			shift
			;;
        -no-curl)
            BUILD_CURL=0
            shift
            ;;
        -no-tesseract)
            BUILD_TESSERACT=0
            shift
            ;;
        -no-wx)
            BUILD_WXWIDGETS=0
            shift
            ;;
        -no-bergamot)
            BUILD_BERGAMOT=0
            shift
            ;;
		-no-openblas)
			BUILD_OPENBLAS=0
			shift
			;;
        *)
            echo "Невідома опція: $1"
            echo "Спробуйте '$0 -help' для отримання списку доступних опцій."
            exit 1
            ;;
    esac
done

mkdir -p ../build/src
mkdir -p ../build/linux/bin
mkdir -p ../build/linux/lib
mkdir -p ../build/linux/include
mkdir -p ../build/linux/lib/pkgconfig
#export PKG_CONFIG_LIBDIR="$(readlink -f ../build/linux/lib/pkgconfig)"
#export PKG_CONFIG_PATH="$(readlink -f ../build/linux/lib/pkgconfig)"
cd ../build/src

if [ "$BUILD_LIBRARY" -eq 1 ]; then
if [ ! -f "./zlib-1.3.2.tar.gz" ]; then
	wget -nv https://github.com/madler/zlib/releases/download/v1.3.2/zlib-1.3.2.tar.gz
	tar -xf zlib-1.3.2.tar.gz
fi
cd ./zlib-1.3.2
mkdir build
cd build
cmake -DCMAKE_INSTALL_PREFIX=../../../linux \
							 ../
echo "Build zlib $(date)"
make -j$(nproc)
make install
cd ../
rm -rf build
cd ../


if [ ! -f "./pcre2-10.49.tar.gz" ]; then
	wget -nv https://github.com/PCRE2Project/pcre2/releases/download/pcre2-10.49/pcre2-10.49.tar.gz
	tar -xf pcre2-10.49.tar.gz
fi
cd pcre2-10.49
./autogen.sh 
mkdir build
cd build
CFLAGS="${CFLAGS:-} -fPIC" ../configure --prefix=$(readlink -f ../../../linux) --host=x86_64-linux-gnu --build=x86_64-linux-gnu
echo "Build pcre2 $(date)"
make -j$(nproc)
make install
cd ../
rm -rf build
cd ../


if [ ! -f "./libjpeg-turbo-3.0.3.tar.gz" ]; then
	wget -nv https://github.com/libjpeg-turbo/libjpeg-turbo/releases/download/3.0.3/libjpeg-turbo-3.0.3.tar.gz
	tar -xf libjpeg-turbo-3.0.3.tar.gz
fi
cd libjpeg-turbo-3.0.3
mkdir build
cd build

cmake \
	-DCMAKE_SYSTEM_PROCESSOR=x86_64 \
	-DCMAKE_INSTALL_PREFIX=../../../linux \
	-DCMAKE_POSITION_INDEPENDENT_CODE=ON \
	-DENABLE_SHARED=OFF \
	-DENABLE_STATIC=ON \
	-DWITH_JPEG8=ON \
	../

echo "Build libjpeg-turbo $(date)"
make -j$(nproc)
make install
cd ../
rm -rf build
cd ../


if [ ! -f "./jbigkit-2.1.tar.gz" ]; then
	wget -nv https://www.cl.cam.ac.uk/~mgk25/jbigkit/download/jbigkit-2.1.tar.gz
	tar -xf jbigkit-2.1.tar.gz
fi
cd jbigkit-2.1
echo "Build jbigkit $(date)"
make -C libjbig \
    -j$(nproc)

cp libjbig/*.h "$(readlink -f ../../linux/include/)"
cp libjbig/*.a "$(readlink -f ../../linux/lib/)"
cd ..


if [ ! -f "./libtiff-4.7.2.tar.gz" ]; then
	wget -nv https://gitlab.com/libtiff/libtiff/-/archive/v4.7.2/libtiff-v4.7.2.tar.gz
	tar -xf libtiff-v4.7.2.tar.gz
fi
cd libtiff-v4.7.2/
mkdir build
cd build
cmake -S .. -B . \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX="$(readlink -f ../../../linux)" \
  -DCMAKE_INSTALL_LIBDIR=lib \
  -DCMAKE_C_FLAGS="-I$(readlink -f ../../../linux)/include" \
  -DCMAKE_EXE_LINKER_FLAGS="-L$(readlink -f ../../../linux)/lib" \
  -DCMAKE_SHARED_LINKER_FLAGS="-L$(readlink -f ../../../linux)/lib" \
  -Dtiff-deprecated=OFF
echo "Build tiff $(date)"
cmake --build . --parallel
cmake --install .
cd ../
rm -rf build
cd ..


if [ ! -f "./libpng-1.6.58.tar.gz" ] ; then
	wget -nv https://download.sourceforge.net/libpng/libpng-1.6.58.tar.gz
	tar -xf libpng-1.6.58.tar.gz
fi
cd libpng-1.6.58
mkdir build
cd build
cmake -DZLIB_ROOT=../../../linux			\
	  -DCMAKE_INSTALL_PREFIX=../../../linux \
	  ../
make 
make install
cd ../
rm -rf build
cd ../
	
fi

if [ "$BUILD_CURL" -eq 1 ]; then
	if [ ! -f "./openssl-3.6.2.tar.gz" ]; then
		wget -nv https://github.com/openssl/openssl/releases/download/openssl-3.6.2/openssl-3.6.2.tar.gz
		tar -xf openssl-3.6.2.tar.gz
	fi
cd openssl-3.6.2
./Configure linux-x86_64 \
	--prefix="$(readlink -f ../../linux)" \
	--openssldir="$(readlink -f ../../linux)" \
    shared \
    no-unit-test \
   	no-idea \
	no-tests \
	-fPIC \
	--libdir=lib \
   	-static-libgcc
echo "Build openssl $(date)"
make -j$(nproc)  
make install_sw
cd ../
echo "--------------------------------------------------"
echo "--------------------------------------------------"
echo "--------------------------------------------------"

if [ ! -f "./libpsl-0.21.5.tar.gz" ]; then
	wget -nv https://github.com/rockdaboot/libpsl/releases/download/0.21.5/libpsl-0.21.5.tar.gz
	tar -xf libpsl-0.21.5.tar.gz
fi
cd libpsl-0.21.5
mkdir build
cd build
CFLAGS="-fPIC" ../configure --build=x86_64-linux-gnu --prefix=$(readlink -f ../../../linux) \
	--enable-static \
	--disable-shared \
	--disable-idn \
	--disable-runtime \
	--enable-builtin
echo "Build libpsl $(date)"
make  
make install
cd ../
rm -rf build
cd ../
echo "--------------------------------------------------"
echo "--------------------------------------------------"
echo "--------------------------------------------------"


if [ ! -f "./curl-8.19.0.tar.xz" ]; then
	wget -nv https://github.com/curl/curl/releases/download/curl-8_19_0/curl-8.19.0.tar.xz
	tar -xf curl-8.19.0.tar.xz
fi
cd curl-8.19.0
mkdir build
cd build
cmake \
	-DCMAKE_INSTALL_PREFIX="$(readlink -f ../../../linux)" \
	-DCMAKE_INSTALL_LIBDIR=lib \
	-DOPENSSL_ROOT_DIR="$(readlink -f ../../../linux)" \
	-DOPENSSL_CRYPTO_LIBRARY="$(readlink -f ../../../linux/lib/libcrypto.so)" \
    -DOPENSSL_SSL_LIBRARY="$(readlink -f ../../../linux/lib/libssl.so)" \
   	-DBUILD_SHARED_LIBS=ON \
    -DCURL_USE_MBEDTLS=OFF \
   	-DCURL_USE_OPENSSL=ON \
	../
echo "Build curl $(date)"
make -j$(nproc) 
make install
cd ../
rm -rf build
cd ../
fi
echo "--------------------------------------------------"
echo "--------------------------------------------------"
echo "--------------------------------------------------"

if [ "$BUILD_WXWIDGETS" -eq 1 ]; then
if [ ! -f "./wxWidgets-3.3.4.tar.bz2" ]; then
	wget -nv https://github.com/wxWidgets/wxWidgets/releases/download/v3.3.4/wxWidgets-3.3.4.tar.bz2
	tar -xf wxWidgets-3.3.4.tar.bz2
fi
cd wxWidgets-3.3.4
cd    build
pkg-config --modversion gtk+-3.0
cmake -DCMAKE_INSTALL_PREFIX=../../../linux -DwxUSE_MEDIACTRL=OFF -DwxBUILD_MONOLITHIC=true \
	-DCMAKE_INSTALL_LIBDIR=lib \
	-DwxUSE_LIBSDL=OFF -DwxUSE_SOUND=OFF -DwxUSE_JOYSTICK=OFF \
	-DwxUSE_WEBREQUEST=OFF \
	-DwxUSE_OPENGL=OFF \
	-DwxUSE_WAYLAND=OFF \
	-DCMAKE_EXE_LINKER_FLAGS="-static-libstdc++ -static-libgcc" \
	../
echo "Build wxWidgets $(date)"
make -j$(nproc) 
make install
cd ../
cd ../
echo "--------------------------------------------------"
echo "--------------------------------------------------"
echo "--------------------------------------------------"
fi


if [ "$BUILD_TESSERACT" -eq 1 ]; then
if [ ! -f "./1.87.0.tar.gz" ]; then
	wget -nv https://github.com/DanBloomberg/leptonica/archive/refs/tags/1.87.0.tar.gz
	tar -xf 1.87.0.tar.gz
fi
cd leptonica-1.87.0
mkdir build
cd build
cmake -DCMAKE_INSTALL_PREFIX=../../../linux	-DCMAKE_INSTALL_LIBDIR=lib \
							 -DENABLE_GIF=OFF -DENABLE_WEBP=OFF -DENABLE_OPENJPEG=OFF \
							 -DBUILD_SHARED_LIBS=ON -DSW_BUILD=OFF ../
echo "Build leptonica $(date)"
make -j$(nproc)
make install
cd ../
rm -rf build
cd ../
echo "--------------------------------------------------"
echo "--------------------------------------------------"
echo "--------------------------------------------------"

if [ ! -f "./5.5.2.tar.gz" ]; then
	wget -nv https://github.com/tesseract-ocr/tesseract/archive/refs/tags/5.5.2.tar.gz
	tar -xf 5.5.2.tar.gz
fi
cd tesseract-5.5.2
./autogen.sh
mkdir build-linux
cd build-linux
LEPTONICA_CFLAGS="-I$(readlink -f ../../../linux/include/leptonica)" LEPTONICA_LIBS="-L$(readlink -f ../../../linux/lib) -lleptonica" ../configure LDFLAGS="-L$(readlink -f ../../../linux/lib) -static-libstdc++ -static-libgcc" --disable-debug --build=x86_64-linux-gnu --without-curl --prefix=$(readlink -f ../../../linux)
echo "Build tesseract $(date)"
make -j$(nproc)
make install
cd ../
rm -rf build-linux
cd ..
fi


if [ "$BUILD_BERGAMOT" -eq 1 ]; then
echo "--------------------------------------------------"
echo "--------------------------------------------------"
echo "--------------------------------------------------"

if [ "$BUILD_OPENBLAS" -eq 1 ]; then
if [ ! -f "./OpenBLAS-0.3.32.tar.gz" ]; then
	wget -nv https://github.com/OpenMathLib/OpenBLAS/releases/download/v0.3.32/OpenBLAS-0.3.32.tar.gz
	tar -xf OpenBLAS-0.3.32.tar.gz
fi
cd OpenBLAS-0.3.32
mkdir build
cd build
cmake  -DCMAKE_BUILD_TYPE=Release  -DDYNAMIC_ARCH=0 -DBINARY=64 -DTARGET=CORE2 -DNO_AVX=1 -NO_AVX2=1 -DUSE_THREAD=0 -DNO_AFFINITY=1 -DBUILD_SHARED_LIBS=ON -DNOFORTRAN=1 -DCMAKE_INSTALL_PREFIX=$(readlink -f ../../../linux) -DCMAKE_INSTALL_LIBDIR=lib ../
echo "Build OpenBLAS $(date)"
make -j$(nproc)
make install
cd ../
rm -rf build
cd ..
fi

git clone https://github.com/mozilla/translations/
cd translations
git checkout c458f2fcb6dd6f890d92ff8272b548a35d1e5c64
git submodule update --init --recursive
ls ../../../
git apply ../../../patch/translations.patch
mkdir build
cd build
cp -r ../inference/ ../../../linux/include
cmake  -DCOMPILE_LIBRARY_ONLY=ON -DCMAKE_SYSTEM_PROCESSOR=x86_64 -DBUILD_ARCH=core2 -DUSE_THREAD=ON -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=$(readlink -f ../../../linux) -DCMAKE_INCLUDE_PATH=$(readlink -f ../../../linux/include/openblas)	-DCMAKE_EXE_LINKER_FLAGS="-static-libstdc++ -static-libgcc" ../
echo "Build translations $(date)"
make -j$(nproc)
cp libmarian.so ../../../linux/lib/
cp inference/src/translator/libbergamot-translator-source.so ../../../linux/lib/
cd ..
rm -rf build
cd ../
fi


wget https://github.com/bblanchon/pdfium-binaries/releases/download/chromium%2F7906/pdfium-linux-x64.tgz
pwd
tar -xvf pdfium-linux-x64.tgz -C ../linux

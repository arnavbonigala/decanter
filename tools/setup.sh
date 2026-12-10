#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
VKD3D_VER=1.19
WINE_TAG=wine-10.0

command -v brew >/dev/null || { echo "Homebrew is required: https://brew.sh"; exit 1; }
for p in spirv-cross vulkan-headers molten-vk; do brew list $p >/dev/null 2>&1 || brew install $p; done
for p in autoconf automake libtool pkg-config bison flex; do brew list $p >/dev/null 2>&1 || brew install $p; done

[ -x .venv/bin/python ] || python3 -m venv .venv
.venv/bin/pip install -q capstone pefile unicorn

mkdir -p deps
if ! perl -MJSON -e1 2>/dev/null; then
    mkdir -p deps/perl
    printf 'package JSON;\nuse JSON::PP ();\nuse Exporter "import";\nour @EXPORT = qw(decode_json encode_json);\n*decode_json = \\&JSON::PP::decode_json;\n*encode_json = \\&JSON::PP::encode_json;\n1;\n' > deps/perl/JSON.pm
    export PERL5LIB="$PWD/deps/perl${PERL5LIB:+:$PERL5LIB}"
fi
v=deps/vkd3d-$VKD3D_VER
if [ ! -d $v ]; then
    curl -fL -o $v.tar.xz https://dl.winehq.org/vkd3d/source/vkd3d-$VKD3D_VER.tar.xz
    tar -C deps -xf $v.tar.xz
fi
if ! cmp -s tools/vkd3d.patch $v/.y0.patch; then
    [ -f $v/.y0.patch ] && (cd $v && patch -s -p1 -R < .y0.patch)
    (cd $v && patch -s -p1 < ../../tools/vkd3d.patch)
    cp tools/vkd3d.patch $v/.y0.patch
    rm -f $v/.libs/libvkd3d-shader.a
fi
if [ ! -f $v/.libs/libvkd3d-shader.a ]; then
    (cd $v && export PATH="$(brew --prefix bison)/bin:$(brew --prefix flex)/bin:$PATH" && { [ -f Makefile ] || ./configure --disable-tests --disable-doxygen-doc --with-spirv-tools=no \
        CPPFLAGS=-I/opt/homebrew/include LDFLAGS=-L/opt/homebrew/lib >/dev/null; } && make -j"$(sysctl -n hw.ncpu)" >/dev/null)
fi

mkdir -p out/idl out/gen
for f in d3d11.idl d3d11_1.idl d3d11_2.idl d3d11_3.idl d3d11_4.idl dxgi.idl dxgi1_2.idl dxgi1_3.idl dxgi1_4.idl dxgi1_5.idl dxgi1_6.idl d3d12.idl d3d12sdklayers.idl d3dcommon.idl unknwn.idl d3d11shader.h; do
    [ -s out/idl/$f ] || curl -fsSL -o out/idl/$f https://raw.githubusercontent.com/wine-mirror/wine/$WINE_TAG/include/$f
done
[ -s out/gl.xml ] || curl -fsSL -o out/gl.xml https://raw.githubusercontent.com/KhronosGroup/OpenGL-Registry/main/xml/gl.xml
echo "setup complete"

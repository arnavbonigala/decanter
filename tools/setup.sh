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
if [ ! -f deps/vkd3d-$VKD3D_VER/.libs/libvkd3d-shader.a ]; then
    curl -fL -o deps/vkd3d-$VKD3D_VER.tar.xz https://dl.winehq.org/vkd3d/source/vkd3d-$VKD3D_VER.tar.xz
    tar -C deps -xf deps/vkd3d-$VKD3D_VER.tar.xz
    (cd deps/vkd3d-$VKD3D_VER && export PATH="$(brew --prefix bison)/bin:$(brew --prefix flex)/bin:$PATH" && ./configure --disable-tests --disable-doxygen-doc --with-spirv-tools=no \
        CPPFLAGS=-I/opt/homebrew/include LDFLAGS=-L/opt/homebrew/lib >/dev/null && make -j"$(sysctl -n hw.ncpu)" >/dev/null)
fi

mkdir -p out/idl out/gen
for f in d3d11.idl dxgi.idl dxgi1_2.idl dxgi1_3.idl dxgi1_4.idl dxgi1_5.idl dxgi1_6.idl d3d12.idl d3d12sdklayers.idl d3dcommon.idl unknwn.idl d3d11shader.h; do
    [ -s out/idl/$f ] || curl -fsSL -o out/idl/$f https://raw.githubusercontent.com/wine-mirror/wine/$WINE_TAG/include/$f
done
echo "setup complete"

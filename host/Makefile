OUT ?= ../out/build
VKD3D ?= $(HOME)/Games/deps/vkd3d-1.19
CFLAGS = -O2 -g -Wall -Wno-unused-parameter -D_DARWIN_C_SOURCE -I../include -I$(VKD3D)/include -I/opt/homebrew/include
LIBS = -L$(VKD3D)/.libs -lvkd3d-shader -Wl,-rpath,$(VKD3D)/.libs -L/opt/homebrew/opt/spirv-cross/lib -lspirv-cross-c -lspirv-cross-msl -lspirv-cross-hlsl -lspirv-cross-cpp -lspirv-cross-glsl -lspirv-cross-reflect -lspirv-cross-util -lspirv-cross-core -lc++
SRCS = selftest.c main.c loader.c thunks.c kernel32.c misc.c rt.c com.c shader.c ../out/gen/com_gen.c
FUNCS ?= nofuncs.c
FRAMEWORKS = -framework Cocoa -framework Metal -framework QuartzCore

$(OUT)/y0host: $(SRCS) user32.m d3d11.m $(FUNCS) host.h com.h
	python3 ../tools/gen_com.py ../out/idl ../out/gen/com_gen.c > /dev/null
	@mkdir -p $(OUT)
	clang -std=gnu11 $(CFLAGS) -c $(SRCS) $(FUNCS)
	clang $(CFLAGS) -fobjc-arc -c user32.m d3d11.m
	clang -o $@ *.o $(FRAMEWORKS) $(LIBS)
	@rm -f *.o

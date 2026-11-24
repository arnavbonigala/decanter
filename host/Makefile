GAME_OUT ?= ../out
OUT ?= $(GAME_OUT)/build
VKD3D ?= ../deps/vkd3d-1.19
CFLAGS = -O2 -g -Wall -Wno-unused-parameter -D_DARWIN_C_SOURCE -I../include -I$(VKD3D)/include -I/opt/homebrew/include
LIBS = $(VKD3D)/.libs/libvkd3d-shader.a $(VKD3D)/.libs/libvkd3d-common.a -L/opt/homebrew/opt/spirv-cross/lib -lspirv-cross-c -lspirv-cross-msl -lspirv-cross-hlsl -lspirv-cross-cpp -lspirv-cross-glsl -lspirv-cross-reflect -lspirv-cross-util -lspirv-cross-core -lc++
SRCS = selftest.c discord.c main.c loader.c thunks.c kernel32.c k32_obj.c k32_mem.c k32_file.c k32_nls.c k32_time.c advapi.c modules.c crt.c ws2.c bcrypt.c ole.c winmm.c misc.c rt.c xsave.c com.c shader.c spvx.c unwind.c xaudio.c mmdev.c hid.c winhttp.c gdi.c eh.c mono.c mono_fs.c steam.c steam_fwd.c steam_gen.c crypt32.c schannel.c d3dcompiler.c d3dreflect.c winextra.c mono_gen.c icall.S ../out/gen/com_gen.c ../out/gen/vk_gen.c ../out/gen/gl_gen.c
VKXML ?= /opt/homebrew/share/vulkan/registry/vk.xml
FUNCS ?= nofuncs.c
FRAMEWORKS = -framework Cocoa -framework Metal -framework QuartzCore -framework AudioToolbox -framework CoreAudio -framework IOKit -framework Network -framework CoreText -framework GameController -framework CoreFoundation -framework ImageIO -framework OpenGL -framework IOSurface -framework Security -framework CoreHaptics -liconv

../out/gen/com_gen.c: ../tools/gen_com.py
	@mkdir -p ../out/gen
	python3 ../tools/gen_com.py ../out/idl $@ > /dev/null

../out/gen/vk_gen.c: ../tools/gen_vk.py
	@mkdir -p ../out/gen
	python3 ../tools/gen_vk.py $(VKXML) /opt/homebrew/include/vulkan/vulkan_core.h $@ > /dev/null

GLXML ?= ../out/gl.xml
$(GLXML):
	@mkdir -p $(dir $@)
	curl -fsSL -o $@ https://raw.githubusercontent.com/KhronosGroup/OpenGL-Registry/main/xml/gl.xml

../out/gen/gl_gen.c: ../tools/gen_gl.py $(GLXML)
	@mkdir -p ../out/gen
	python3 ../tools/gen_gl.py $(GLXML) $@ > /dev/null

$(OUT)/y0host: $(SRCS) mono_bridge.h opengl.m vulkan.m user32.m d3d11.m d3d12.m shader12.h xinput.m $(FUNCS) host.h com.h k32.h steam_gen.h ../tools/gen_com.py
	@mkdir -p $(OUT)
	clang -std=gnu11 $(CFLAGS) -c $(SRCS) $(FUNCS)
	clang $(CFLAGS) -fobjc-arc -c user32.m d3d11.m d3d12.m xinput.m vulkan.m opengl.m
	clang -o $@ *.o $(FRAMEWORKS) $(LIBS)
	@rm -f *.o

LIFTED ?= $(GAME_OUT)/lifted
LIFT_OBJ = $(GAME_OUT)/lifted_obj
LIFT_CFLAGS ?= -std=gnu11 -O2 -gline-tables-only -mcpu=apple-m1 -DY0_TSO -w -fno-strict-aliasing -I../include -I$(LIFTED)
LIFT_SRCS = $(wildcard $(LIFTED)/*.c)
LIFT_OBJS = $(patsubst $(LIFTED)/%.c,$(LIFT_OBJ)/%.o,$(LIFT_SRCS))

$(LIFT_OBJ)/%.o: $(LIFTED)/%.c $(wildcard ../include/*.h)
	@mkdir -p $(LIFT_OBJ)
	@clang $(LIFT_CFLAGS) $$([ $$(stat -f%z $<) -gt 6000000 ] && echo -O1) -c $< -o $@

game: $(LIFT_OBJS) $(SRCS) mono_bridge.h opengl.m vulkan.m user32.m d3d11.m d3d12.m shader12.h xinput.m host.h com.h k32.h steam_gen.h ../tools/gen_com.py
	@mkdir -p $(OUT)
	clang -std=gnu11 $(CFLAGS) -c $(SRCS)
	clang $(CFLAGS) -fobjc-arc -c user32.m d3d11.m d3d12.m xinput.m vulkan.m opengl.m
	clang -o $(OUT)/y0game *.o $(LIFT_OBJS) $(FRAMEWORKS) $(LIBS) -Wl,-stack_size,0x4000000
	@rm -f *.o

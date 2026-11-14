OUT ?= ../out/build
CFLAGS = -O2 -g -Wall -Wno-unused-parameter -D_DARWIN_C_SOURCE -I../include
SRCS = selftest.c main.c loader.c thunks.c kernel32.c misc.c rt.c com.c ../out/gen/com_gen.c
FUNCS ?= nofuncs.c
FRAMEWORKS = -framework Cocoa -framework Metal -framework QuartzCore

$(OUT)/y0host: $(SRCS) user32.m d3d11.m $(FUNCS) host.h com.h
	python3 ../tools/gen_com.py ../out/idl ../out/gen/com_gen.c > /dev/null
	@mkdir -p $(OUT)
	clang -std=gnu11 $(CFLAGS) -c $(SRCS) $(FUNCS)
	clang $(CFLAGS) -fobjc-arc -c user32.m d3d11.m
	clang -o $@ *.o $(FRAMEWORKS)
	@rm -f *.o

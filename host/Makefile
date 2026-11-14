OUT ?= ../out/build
CFLAGS = -O2 -g -Wall -Wno-unused-parameter -D_DARWIN_C_SOURCE -I../include
SRCS = main.c loader.c thunks.c kernel32.c misc.c rt.c
FUNCS ?= nofuncs.c
FRAMEWORKS = -framework Cocoa -framework Metal -framework QuartzCore

$(OUT)/y0host: $(SRCS) user32.m $(FUNCS) host.h
	@mkdir -p $(OUT)
	clang -std=gnu11 $(CFLAGS) -c $(SRCS) $(FUNCS)
	clang $(CFLAGS) -fobjc-arc -c user32.m
	clang -o $@ *.o $(FRAMEWORKS)
	@rm -f *.o

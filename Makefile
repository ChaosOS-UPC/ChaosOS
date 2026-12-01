# ChaosOS — Makefile comú
CC = gcc
CFLAGS = -Wall -Wextra -g
LDLIBS = -pthread

BINS := $(if $(wildcard src/chaos_launcher.c),chaos_launcher) $(if $(wildcard src/mouse_troll.c),mouse_troll) $(if $(wildcard window.c),win_troll) $(if $(wildcard update_troll.c),update_troll) $(if $(wildcard src/printTroll.c),print_troll) $(if $(wildcard src/ReproducirSonido.c),alert_troll)
LIBS := $(if $(wildcard src/key_troll.c),lib_key.so)

.PHONY: all clean
all: $(LIBS) $(BINS)

lib_key.so: src/key_troll.c
	$(CC) $(CFLAGS) -fPIC -shared -o $@ $< -ldl

win_troll: window.c
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

update_troll: update_troll.c
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

print_troll: src/printTroll.c
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

alert_troll: src/ReproducirSonido.c
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

%: src/%.c
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

clean:
	rm -f *.so chaos_launcher mouse_troll win_troll update_troll print_troll alert_troll

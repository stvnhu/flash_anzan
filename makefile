
main: src/main.c src/audio.c
	cc -o main src/main.c src/audio.c $(shell pkg-config --cflags gtk4) $(shell pkg-config --libs gtk4)

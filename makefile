
main: main.c
	gcc -o main main.c $(shell pkg-config --cflags gtk4) $(shell pkg-config --libs gtk4)

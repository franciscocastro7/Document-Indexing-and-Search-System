CC = gcc

CFLAGS = -Wall -g -Iinclude $(shell pkg-config --cflags glib-2.0)
LDFLAGS = $(shell pkg-config --libs glib-2.0)

all: folders dserver dclient

dserver: bin/dserver

dclient: bin/dclient

folders:
	@mkdir -p src include obj bin tmp

# Compilar o servidor
bin/dserver: obj/dserver.o obj/document.o obj/communication.o
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

# Compilar o cliente
bin/dclient: obj/dclient.o obj/communication.o
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

# Compilar os arquivos .c para .o
obj/%.o: src/%.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f obj/* bin/* tmp/fifos/*

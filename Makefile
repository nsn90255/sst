.PHONY : all
CC = gcc
CFLAGS = -Wall -pedantic -std=c23
SRC = main.c
BIN = sst
VALFLAGS = --leak-check=full --track-origins=yes --show-leak-kinds=all

all: sst test clean

sst: 
	${CC} -o ${BIN} ${SRC} ${CFLAGS}

test: 
	valgrind ${VALFLAGS} ./${BIN}
clean : 
	rm ${BIN}

.PHONY : all
CC = gcc
CFLAGS = -Wall -pedantic -std=c23 -O0 -g
SRC = main.c
BIN = sst
#VALFLAGS = --leak-check=full --track-origins=yes --show-leak-kinds=all
ASAN = -fsanitize=address -fno-omit-frame-pointer

all: sst test clean

sst: 
	${CC} -o ${BIN} ${SRC} ${CFLAGS} 
asan:
	${CC} -o ${BIN} ${SRC} ${CFLAGS} ${ASAN}
test:
	./${BIN}
valgrind: 
	valgrind ${VALFLAGS} ./${BIN}
clean : 
	rm ${BIN}

.PHONY : all
CC = gcc
SRC = src/sst.c
INCLUDE = -I./raylib/include
LIB = -L./raylib/lib -lraylib -lglfw -lGL -lm -lpthread -ldl -lrt -lX11
CFLAGS = -Wall -Wpedantic -Wextra -std=c23 -O0 -g
BIN = binary
ASAN = -fsanitize=address -fno-omit-frame-pointer

all: asan test clean

sst: 
	${CC} ${SRC} ${INCLUDE} ${LIB} -o ${BIN} ${CFLAGS} 
asan:               
	${CC} ${SRC} ${INCLUDE} ${LIB} -o ${BIN} ${CFLAGS} ${ASAN}
test:
	./${BIN}
clean : 
	rm ${BIN}

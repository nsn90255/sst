.PHONY : all
CC = gcc
CXX = g++
CSRC = src/sst.c
CXXSRC = src/cuda_sst.cpp
INCLUDE = -I./raylib/include
LIB = -L./raylib/lib -lraylib -lglfw -lGL -lm -lpthread -ldl -lrt -lX11
CFLAGS = -Wall -Wpedantic -Wextra -std=c23 -O0 -g -c
CXXFLAGS = -c
COBJ = sst.o
CXXOBJ = cuda_sst.o
BIN = binary
ASAN = -fsanitize=address -fno-omit-frame-pointer

all: sst cuda_sst link test clean

sst:
	${CC} ${CSRC} ${INCLUDE} -o ${COBJ} ${CFLAGS}

cuda_sst:
	${CXX} ${CXXSRC} -o ${CXXOBJ} ${CXXFLAGS} 

link:
	${CXX} ${COBJ} ${LIB} ${CXXOBJ} -o ${BIN}

test:
	./${BIN}

clean: 
	rm ${BIN}

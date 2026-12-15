.PHONY : all
CC = gcc
CXX = g++
CUCC = nvcc
CSRC = src/sst.c
CUSRC = src/cuda_sst.cu
INCLUDE = -I./raylib/include
LIB = -L./raylib/lib -lraylib -lglfw -lGL -lm -lpthread -ldl -lrt -lX11
CULIB = -L/opt/cuda/lib64 -lcudart -lstdc++
CFLAGS = -Wall -Wpedantic -Wextra -std=c99 -O0 -g -c
CXXFLAGS = -c
COBJ = sst.o
CUOBJ = cuda_sst.o
BIN = binary
ASAN = -fsanitize=address -fno-omit-frame-pointer

all: sst cuda_sst link test clean

sst:
	${CC} ${CSRC} ${INCLUDE} -o ${COBJ} ${CFLAGS} ${ASAN}

cuda_sst:
	${CUCC} ${CUSRC} -o ${CUOBJ} ${CXXFLAGS}

link:
	${CC} ${COBJ} ${LIB} ${CUOBJ} -o ${BIN} ${ASAN} ${CULIB}

test:
	./${BIN}

clean: 
	rm ${BIN} *.o

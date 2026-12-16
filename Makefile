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
NVCCFLAGS = -Xcompiler="-Wall, -Wextra" -O0 -g -c
COBJ = sst.o
CUOBJ = cuda_sst.o
BIN = binary
ASAN = -fsanitize=address -fno-omit-frame-pointer
NVCCASAN = -Xcompiler="-fsanitize=address, -fno-omit-frame-pointer"

all: sst cuda_sst link test clean

sst:
	${CC} ${CSRC} ${INCLUDE} -o ${COBJ} ${CFLAGS} ${ASAN}

cuda_sst:
	${CUCC} ${CUSRC} -o ${CUOBJ} ${NVCCFLAGS} ${NVCCASAN}

link:
	${CC} ${COBJ} ${LIB} ${CUOBJ} -o ${BIN} ${CULIB} ${ASAN}

test:
	ASAN_OPTIONS=protect_shadow_gap=0 ./${BIN}

test_cuda:
	ASAN_OPTIONS=protect_shadow_gap=0 ./${BIN} -c

clean: 
	rm ${BIN} *.o

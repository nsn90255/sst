.PHONY : all
CC = gcc
CUCC = nvcc
# use hipcc if on an old ubuntu version
HIPCC = clang
CSRC = src/sst.c
CUSRC = src/cuda_sst.cu
HIPSRC = src/hip_sst.hip
INCLUDE = -I./raylib/include
LIB = -L./raylib/lib -lraylib -lglfw -lGL -lm -lpthread -ldl -lrt -lX11
CULIB = -L/opt/cuda/lib64 -lcudart -lstdc++
HIPLIB = -L/opt/rocm/lib -lamdhip64
COBJ = sst.o
CUOBJ = cuda_sst.o
HIPOBJ = hip_sst.o
CFLAGS = -Wall -Wpedantic -Wextra -std=c99 -O0 -g -c
NVCCFLAGS = -Xcompiler="-Wall, -Wextra" -O0 -g -c
HIPFLAGS = -Wall -Wpedantic -Wextra -O0 -g -c -fPIE
BIN = binary
ASAN = -fsanitize=address -fno-omit-frame-pointer
NVCCASAN = -Xcompiler="-fsanitize=address, -fno-omit-frame-pointer"

all: sst cuda_sst hip_sst link test clean

sst:
	${CC} ${CSRC} ${INCLUDE} -o ${COBJ} ${CFLAGS} ${ASAN}

cuda_sst:
	${CUCC} ${CUSRC} -o ${CUOBJ} ${NVCCFLAGS} ${NVCCASAN}

hip_sst:	
	${HIPCC} ${HIPSRC} -o ${HIPOBJ} ${HIPFLAGS} ${ASAN}

link:
	${CC} ${COBJ} ${LIB} ${CUOBJ} ${CULIB} ${HIPOBJ} ${HIPLIB} -o ${BIN} ${ASAN}

test:
	ASAN_OPTIONS=protect_shadow_gap=0 ./${BIN}

test_cuda:
	ASAN_OPTIONS=protect_shadow_gap=0 ./${BIN} -c

test_hip:
	ASAN_OPTIONS=protect_shadow_gap=0 ./${BIN} -h

clean: 
	rm ${BIN} *.o

#include <iostream>
#include <cuda_runtime.h>
#include "sst.h"

__global__ void convolution_kernel()
//   (struct pulse *x, int xelements,
//    struct pulse *h, int helements)
{
    if (threadIdx.x == 0)
        printf("Hello from cuda kernel\n");
}
                                    
extern "C" struct DiscreteSignal *cuda_discrete_convolution
    (struct DiscreteSignal x, struct DiscreteSignal h);

struct DiscreteSignal *cuda_discrete_convolution
    (struct DiscreteSignal x, struct DiscreteSignal h)
{
    std::cout << "Hello from cuda caller\n";

    const int blocks = 1;
    const int threads = 1024;
    struct pulse *cuda_x;
    cudaMalloc(&cuda_x, sizeof(pulse) * x.elements);
    if (cuda_x == NULL)
        return NULL;
    convolution_kernel<<<blocks, threads>>>();
    cudaMemcpy(cuda_x, x.pulses,
               x.elements, cudaMemcpyHostToDevice);
    cudaFree(cuda_x);
    return NULL;
}    

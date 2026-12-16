/* sst.c
   Copyright (C) 2026 H.V

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <https://www.gnu.org/licenses/>.

   Written by H.V.
*/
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
    // get y bounds & element count
    const int y_start = x.pulses[0].x + h.pulses[0].x;
    const int y_end = x.pulses[x.elements - 1].x + h.pulses[h.elements - 1].x;
    const int max_y_elements = y_end - y_start + 1;
    // prepare cuda arrays
    struct pulse *cuda_y;
    struct pulse *cuda_x;
    struct pulse *cuda_h;
    cudaMalloc(&cuda_y, sizeof(pulse) * max_y_elements);
    cudaMalloc(&cuda_x, sizeof(pulse) * x.elements);
    cudaMalloc(&cuda_h, sizeof(pulse) * h.elements);
    if (cuda_y == NULL || cuda_x == NULL || cuda_h == NULL)
        return NULL;
    cudaMemcpy(cuda_x, x.pulses,
               sizeof(pulse) * x.elements, 
               cudaMemcpyHostToDevice);
    cudaMemcpy(cuda_h, h.pulses,
               sizeof(pulse) * h.elements, 
               cudaMemcpyHostToDevice);
    // perform convolution
    const int blocks = 1;
    const int threads = 1024;
    convolution_kernel<<<blocks, threads>>>();
    cudaDeviceSynchronize();
    // prepare return signal y
    struct DiscreteSignal *y = 
        (struct DiscreteSignal *)malloc(sizeof(struct DiscreteSignal));
    if (y == NULL)
        return NULL;
    y->pulses =
        (struct pulse *)malloc(sizeof(struct pulse) * max_y_elements);
    y->elements = max_y_elements;

    cudaMemcpy(y->pulses, cuda_y,
               y->elements, cudaMemcpyDeviceToHost);
    cudaFree(cuda_y);
    cudaFree(cuda_x);
    cudaFree(cuda_h);

    free(y->pulses);    
    free(y);
    //return y;
    return NULL;
}

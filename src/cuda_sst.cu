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

struct tupple
{
    int min;
    int max;
};
struct tupple *get_min_max(struct pulse *y, int yelements)
{
    struct tupple *t = (struct tupple *)malloc(sizeof(struct tupple));
    int min = INT_MAX;
    int max = INT_MIN;
    for (int i = 0; i < yelements; i++)
    {
        if (y[i].y < min) {
            min = y[i].y;
        } else if (y[i].y > max) {
            max = y[i].y;
        } 
    }
    t->min = min;
    t->max = max;
    return t;
}
__global__ void convolution_kernel
   (const int y_start,     const int y_end,
    struct pulse *y, const int yelements,
    struct pulse *x, const int xelements,
    struct pulse *h, const int helements)
{
    const long int gtid = threadIdx.x + 1024 * blockIdx.x;
    if (gtid == 0)
        printf("Hello from cuda kernel\n");
    __syncthreads();
 
    if (gtid < yelements) {
        int sum = 0;
        // prevent out of bounds read for h and x
        for (long int n = 0; n < xelements && gtid-n >= 0; n++)
        {
            // the discrete convolution may attempt to access a zero value
            // not represented in the h array.
            int hval = 0;
            if (gtid-n < helements) {
                hval = h[gtid-n].y;
            }
            sum += x[n].y * hval;
        }
        y[gtid] = (struct pulse){y_start + gtid, sum};
    }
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
    const int blocks = 64;
    const int threads = 1024;
    convolution_kernel<<<blocks, threads>>>(y_start, y_end,
                                            cuda_y, max_y_elements,
                                            cuda_x, x.elements,
                                            cuda_h, h.elements);
    cudaDeviceSynchronize();
    // prepare return signal y
    struct DiscreteSignal *y = 
        (struct DiscreteSignal *)malloc(sizeof(struct DiscreteSignal));
    if (y == NULL)
        return NULL;
    y->pulses =
        (struct pulse *)malloc(sizeof(struct pulse) * max_y_elements);
    y->elements = max_y_elements;
    const struct tupple *t= get_min_max(y->pulses, y->elements);
    y->miny = t->min;
    y->maxy = t->max;
//    cudaMemcpy(&y->miny, &dminy,
//               sizeof(int), 
//               cudaMemcpyDeviceToHost);
//    cudaMemcpy(&y->maxy, &dmaxy,
//               sizeof(int),
//               cudaMemcpyDeviceToHost);
    cudaMemcpy(y->pulses, cuda_y,
               sizeof(pulse) * y->elements, 
               cudaMemcpyDeviceToHost);
    cudaFree(cuda_y);
    cudaFree(cuda_x);
    cudaFree(cuda_h);
    return y;
}

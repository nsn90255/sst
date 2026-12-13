#include <iostream>
#include "sst.h"

extern "C" struct DiscreteSignal *cuda_discrete_convolution
    (struct DiscreteSignal x, struct DiscreteSignal h);

struct DiscreteSignal *cuda_discrete_convolution
    (struct DiscreteSignal x, struct DiscreteSignal h)
{
    std::cout << "from cuda\n";
    return NULL;
}    

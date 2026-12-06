#include <stdio.h>
#include <stdlib.h>

struct pulse
{
    int x;
    int y;
};
/* these represent finite signals such that values not 
 * in the array of pulses are zero. */
struct DiscreteSignal
{
    size_t elements;
    struct pulse *pulses;
};

/* 
 * take in two discrete signals -> return their discrete convolution
 * in 1d, for each output : 
 * y[k] = sum [of n from -inf to +inf] of x[n]h[k-n]
 * => the non-zero values of x control n 
 * (ie, if the first and last non zero elements of x are -l and +p,
 * then n belongs to [-l, ..., +p])
 * => the non-zero bounds of x, h are used for the number of elements of y
 * (ie, if the first and last non zero elements of h are -j and +t,
 * then y contains [length(-l -> p) + length(-j -> t) - 1] number of elements
 * => similarly, the bounds of x, h tell the bounds of y
 * the indices of which are 
 * y_start = x_start + h_start
 * y_end = x_end + h_end
 * h slides butt-first from the left into the stationary x
 *
 * example :
 * let a (x, y) : { (-1, 5), (0, 4), (1, 3), (2, 5) }
 * let b (x, y) : { (-4, 3), (-3, 2) }
 * let c = a * b be the discrete convolution of a and b
 * It follows that each element in c will be the sum of (4 + 2 - 1 =) 5 products
 * And the first and last non-zero values of c will be -5 and -1
 * y = { (-5, 15), (-4, 22), (-3, 17), (-2, 21), (-1, 10) }
 */
struct DiscreteSignal *discrete_convolution(
    struct DiscreteSignal x, struct DiscreteSignal h) 
{
    struct DiscreteSignal *c = malloc(sizeof(struct DiscreteSignal));
    c->elements = 0;

    const int c_start = x.pulses[0].x + h.pulses[0].x;
    const int c_end = x.pulses[x.elements - 1].x + h.pulses[h.elements - 1].x;
    const int max_c_elements = c_end - c_start + 1;
    printf("c_start %d\nc_end %d\n", c_start, c_end);
    printf("max_c_elements %d\n", max_c_elements);

    c->pulses = malloc(sizeof(struct pulse) * max_c_elements);
    
    for (int k = 0; k < max_c_elements ; k++)
    {
        int sum = 0;
        // prevent out of bounds read for h and x
        for (int n = 0; k-n >= 0 && n < x.elements ; n++) // && k-n < h.elements
        {
            // the discrete convolution may attempt to access a zero value
            // not represented in the h array.
            int hval = 0;
            if (k-n < h.elements) {
                hval = h.pulses[k-n].y;
            }
            
            sum += x.pulses[n].y * hval;
        }
        c->pulses[k] = (struct pulse){c_start + k, sum};
        c->elements += 1;
        printf("k = %d, c = %d\n", k, c->pulses[k].y);
    }
    return c;
}

int main(void)
{
    struct pulse _a[] = { {-1, 5}, {0, 4}, {1, 3}, {2, 5} };
    struct pulse _b[] = { {-4, 3}, {-3, 2} };
    struct DiscreteSignal a = { 4, _a };
    struct DiscreteSignal b = { 2, _b };

    struct DiscreteSignal *c = discrete_convolution(a, b);

    printf("c elements : %ld\n", c->elements);
    for (size_t i = 0; i < c->elements; i++)
    {
        printf("x = %d, y = %d\n", c->pulses[i].x, c->pulses[i].y);
    }
    free(c->pulses);
    free(c);    
    return 0;
}

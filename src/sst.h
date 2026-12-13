struct pulse
{
    int x;
    int y;
};
/* these represent finite signals such that values not
 * in the array of pulses are zero. */
struct DiscreteSignal
{
    int elements;
    struct pulse *pulses;
    int miny;
    int maxy;
};

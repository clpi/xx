#include "util.h"
#include <stdlib.h>

int rand_int(int min, int max) {
    if (max <= min) return min;
    return min + (rand() % (max - min + 1));
}

int clamp(int v, int lo, int hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}


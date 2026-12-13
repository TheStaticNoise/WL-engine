#include "algorithm.h"
#include <cstddef>
#include <cstdlib>
#include <vector>
using namespace WL_engine::algorithm;
// not type safe, copies into a buffer
unsigned int bloom(colorStd** src, colorStd* dest, std::size_t H, std::size_t W, unsigned char t, unsigned char min_carry) {
    std::size_t hArrS = H * sizeof(unsigned char*);
    std::size_t size = H * W;
    unsigned char* arena = (unsigned char*)calloc(1, hArrS + size);

    unsigned char** w = (unsigned char**) arena;
    unsigned char* data = arena + hArrS;

    for (std::size_t i = 0; i < H; i++) {
        w[i] = data + (i * W);
    }
    for (auto i = 0; i < H; i++) {
        for (auto a = 0; a < W; a++) {
            auto b = src[i][a].brightness();
            if (b >= t) {
                w[i][a] = b;
            }
        }
    }
    // we've got the brightness map, now we need the blurring algorithm, first

    for (auto i = 0; i < H; i++) {
        for (auto a = 0; a < W; a++) {
            unsigned char carrier = w[i][a] / t;
            if (w[i][a] >= min_carry) {
                // Spread to neighbors with bounds checks
                if (i > 0)     w[i-1][a] += carrier;  // up
                if (i < H - 1) w[i+1][a] += carrier;  // down
                if (a > 0)     w[i][a-1] += carrier;  // left
                if (a < W - 1) w[i][a+1] += carrier;  // right
            }
        }
    }
    return 0;
}

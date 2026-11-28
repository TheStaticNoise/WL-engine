// ALGORITHM COLSTD TEST
#include <iostream>
#include <vector>
#include "../Renderer/algorithm/algorithm.h"
using namespace WL_engine::algorithm;

int main() {
    colorStd q (255, 254, 255, 0);
    unsigned char alphas[] = {0, 16, 32, 64, 128, 255};
    for (int i = 0; i < 6; i++) {
        q.A = alphas[i];
        std::cout << "brightness at ALPHA " << (int)alphas[i] << " = " << (int)q.brightness() << "\n";
    }
    return 0;
}

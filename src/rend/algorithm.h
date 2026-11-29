#pragma once

#include <cstdint>
#include <vector>
namespace WL_engine {
    namespace algorithm {
        struct colorStd {
            union {
                struct {unsigned char R, G, B, A;};
                uint32_t packed;
            };
            // Default
            colorStd() : R(0), G(0), B(0), A(255) {}

            // constructor
            colorStd(unsigned char r, unsigned char g, unsigned char b, unsigned char a = 255)
                : R(r), G(g), B(b), A(a) {}

            // AVG blend
            colorStd blend(const colorStd& other) const {
                return colorStd(
                    (R >> 1) + (other.R >> 1),
                    (G >> 1) + (other.G >> 1),
                    (B >> 1) + (other.B >> 1),
                    (A >> 1) + (other.A >> 1)
                );
            }

            // Invert
            colorStd invert() const {
                return colorStd(255 - R, 255 - G, 255 - B, A);
            }
            unsigned char brightness() const {
                return ((R + G + B) * A + (3 * 255 / 2)) / (3 * 255);
            }
            // Compare
            bool operator==(const colorStd& o) const {
                return packed == o.packed;
            }

            colorStd operator+(const colorStd& o) const {
                return colorStd(
                    (R + o.R > 255) ? 255 : R + o.R,
                    (G + o.G > 255) ? 255 : G + o.G,
                    (B + o.B > 255) ? 255 : B + o.B,
                    (A + o.A > 255) ? 255 : A + o.A
                );
            }

            colorStd operator+=(const unsigned char u) const {
                return colorStd(
                    (R + u > 255) ? 255 : R + u,
                    (G + u > 255) ? 255 : G + u,
                    (B + u > 255) ? 255 : B + u,
                    A
                );
            };

            colorStd& operator+=(const colorStd& o) {
                R = (R + o.R > 255) ? 255 : R + o.R;
                G = (G + o.G > 255) ? 255 : G + o.G;
                B = (B + o.B > 255) ? 255 : B + o.B;
                A = (A + o.A > 255) ? 255 : A + o.A;
                return *this;
            }
        };
        // size is always 3!!!
        std::vector<int> bloom(int init[3]); // arrays are just more lightweight to pass forward

    }
}

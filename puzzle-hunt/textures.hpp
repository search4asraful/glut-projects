#ifndef PUZZLE_HUNT_TEXTURES_HPP
#define PUZZLE_HUNT_TEXTURES_HPP

#include "gl_compat.hpp"
#include <cstdint>
#include <cmath>
#include <algorithm>
#include <vector>
#include "types.hpp"

namespace Textures {

inline unsigned char clampByte(int v) {
    if (v < 0) return 0;
    if (v > 255) return 255;
    return static_cast<unsigned char>(v);
}

inline int hash2D(int x, int y, int seed) {
    uint32_t n = static_cast<uint32_t>(x) * 374761393u
               + static_cast<uint32_t>(y) * 668265263u
               + static_cast<uint32_t>(seed) * 1442695041u;
    n = (n ^ (n >> 13)) * 1274126177u;
    return static_cast<int>((n ^ (n >> 16)) & 0x7FFFFFFFu);
}

inline float smoothNoise(float x, float y, int seed) {
    int ix = static_cast<int>(std::floor(x));
    int iy = static_cast<int>(std::floor(y));
    float fx = x - ix;
    float fy = y - iy;
    fx = fx * fx * (3.0f - 2.0f * fx);
    fy = fy * fy * (3.0f - 2.0f * fy);

    float v00 = (hash2D(ix,     iy,     seed) & 1023) / 1023.0f;
    float v10 = (hash2D(ix + 1, iy,     seed) & 1023) / 1023.0f;
    float v01 = (hash2D(ix,     iy + 1, seed) & 1023) / 1023.0f;
    float v11 = (hash2D(ix + 1, iy + 1, seed) & 1023) / 1023.0f;

    float a = v00 + (v10 - v00) * fx;
    float b = v01 + (v11 - v01) * fx;
    return a + (b - a) * fy;
}

inline float fbm(float x, float y, int seed) {
    float val = 0.0f;
    float amp = 0.5f;
    for (int i = 0; i < 4; ++i) {
        val += amp * smoothNoise(x, y, seed + i * 31);
        x *= 2.0f;
        y *= 2.0f;
        amp *= 0.5f;
    }
    return val;
}

inline GLuint upload256(const std::vector<unsigned char>& data) {
    GLuint id = 0;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGB, 256, 256, GL_RGB, GL_UNSIGNED_BYTE, data.data());
    return id;
}

inline void generateAll(GameContext& ctx) {
    const int S = 256;
    std::vector<unsigned char> buf(S * S * 3);
    auto setPx = [&](int x, int y, int r, int g, int b) {
        size_t idx = static_cast<size_t>((y * S + x) * 3);
        buf[idx + 0] = clampByte(r);
        buf[idx + 1] = clampByte(g);
        buf[idx + 2] = clampByte(b);
    };

    // 1. Aged Wainscoted Damask Wall (256x256)
    for (int y = 0; y < S; ++y) {
        bool isWainscot = (y < 84);
        bool isDadoRail = (y >= 80 && y <= 88);
        bool isCrown = (y >= 244);
        for (int x = 0; x < S; ++x) {
            int grain = (hash2D(x, y, 17) % 9) - 4;
            float age = fbm(x * 0.03f, y * 0.03f, 11) * 18.0f - 9.0f;

            if (isDadoRail || isCrown) {
                int bevel = ((y == 80 || y == 88 || y == 244) ? -14 : 6);
                int t = 54 + bevel + grain;
                setPx(x, y, t + 14, t + 2, t - 8);
            } else if (isWainscot) {
                int px = x % 64;
                bool outerBevel = (px < 3 || px > 60 || y < 6 || y > 75);
                bool innerInset = (px >= 8 && px <= 55 && y >= 12 && y <= 69);
                int woodWave = static_cast<int>(std::sin(x * 0.14f + fbm(x * 0.05f, y * 0.02f, 23) * 4.0f) * 6.0f);
                int shade = outerBevel ? -12 : (innerInset ? -4 : 8);
                int base = 60 + shade + woodWave + grain;
                setPx(x, y, base + 16, base + 3, base - 10);
            } else {
                // Muted Victorian damask wallpaper with subtle age patina
                float motif = std::sin(x * 0.1963f) * std::cos((y - 88) * 0.1963f);
                bool stripe = ((x / 32) % 2 == 0);
                int base = (stripe ? 72 : 66) + static_cast<int>(motif * 6.0f + age) + grain;
                setPx(x, y, base + 2, base, base + 3);
            }
        }
    }
    ctx.texWall = upload256(buf);

    // 2. Aged Oak Plank Floor (256x256)
    for (int y = 0; y < S; ++y) {
        int plankRow = y / 32;
        int yIn = y % 32;
        int offset = (plankRow % 2) * 64 + ((plankRow % 3) * 32);
        for (int x = 0; x < S; ++x) {
            int sx = (x + offset) % S;
            int plankCol = sx / 128;
            int xIn = sx % 128;
            bool seam = (yIn == 0 || xIn == 0);
            bool bevel = (yIn == 1 || yIn == 31 || xIn == 1 || xIn == 127);

            int plankTint = (hash2D(plankCol, plankRow, 43) % 22) - 11;
            float grainWave = fbm(sx * 0.025f, y * 0.18f, 59 + plankRow * 7);
            int streak = static_cast<int>((grainWave - 0.5f) * 26.0f) + (hash2D(x, y, 61) % 7) - 3;

            if (seam) {
                setPx(x, y, 18, 12, 8);
            } else if (bevel) {
                int b = 46 + plankTint / 2;
                setPx(x, y, b + 12, b, b - 12);
            } else {
                int base = 76 + plankTint + streak;
                setPx(x, y, base + 18, base - 1, base - 20);
            }
        }
    }
    ctx.texFloor = upload256(buf);

    // 3. Coffered Timber Ceiling (256x256)
    for (int y = 0; y < S; ++y) {
        for (int x = 0; x < S; ++x) {
            int cx = x % 128;
            int cy = y % 128;
            bool beam = (cx < 10 || cx > 117 || cy < 10 || cy > 117);
            bool recess = (cx >= 18 && cx <= 109 && cy >= 18 && cy <= 109);
            int grain = (hash2D(x, y, 79) % 9) - 4;
            int base = (beam ? 36 : (recess ? 56 : 46)) + grain;
            setPx(x, y, base + 6, base + 1, base - 5);
        }
    }
    ctx.texCeiling = upload256(buf);

    // 4. Figured Dark Walnut Wood (256x256)
    for (int y = 0; y < S; ++y) {
        for (int x = 0; x < S; ++x) {
            float n = fbm(x * 0.04f, y * 0.015f, 91);
            int wave = static_cast<int>(std::sin(x * 0.12f + n * 7.5f) * 12.0f);
            int fine = (hash2D(x, y, 107) % 7) - 3;
            int base = 62 + wave + fine;
            setPx(x, y, base + 20, base - 4, base - 20);
        }
    }
    ctx.texWood = upload256(buf);

    // 5. Woven Persian Rug (256x256)
    for (int y = 0; y < S; ++y) {
        for (int x = 0; x < S; ++x) {
            int dx = std::abs(x - 128);
            int dy = std::abs(y - 128);
            int edge = std::max(dx, dy);
            int weave = ((x + y) % 2 == 0 ? 4 : -4) + (hash2D(x, y, 137) % 11) - 5;
            float dist = std::sqrt(static_cast<float>(dx * dx + dy * dy));

            if (edge > 114) {
                setPx(x, y, 138 + weave, 106 + weave, 46 + weave);
            } else if (edge > 98 || (edge > 88 && edge < 93)) {
                bool filigree = ((x / 8 + y / 8) % 2 == 0);
                setPx(x, y, (filigree ? 128 : 30) + weave, (filigree ? 96 : 36) + weave, (filigree ? 42 : 62) + weave);
            } else if (dist < 42.0f && (dist > 34.0f || (dx + dy < 24))) {
                setPx(x, y, 140 + weave, 108 + weave, 48 + weave);
            } else {
                bool motif = (((dx % 24) < 4) && ((dy % 24) < 4));
                setPx(x, y, (motif ? 132 : 96) + weave, (motif ? 98 : 24) + weave, (motif ? 40 : 24) + weave);
            }
        }
    }
    ctx.texRug = upload256(buf);

    // 6. Veined Dark Marble (256x256)
    for (int y = 0; y < S; ++y) {
        for (int x = 0; x < S; ++x) {
            float n = fbm(x * 0.025f, y * 0.025f, 173);
            float vein = std::abs(std::sin((x * 0.03f + y * 0.02f) + n * 6.5f));
            float sharp = std::pow(1.0f - vein, 5.0f);
            int base = 148 + static_cast<int>((n - 0.5f) * 32.0f + sharp * 48.0f);
            setPx(x, y, base, base - 2, base - 6);
        }
    }
    ctx.texMarble = upload256(buf);

    // 7. Brushed Aged Iron & Brass Patina (256x256)
    for (int y = 0; y < S; ++y) {
        for (int x = 0; x < S; ++x) {
            float streak = fbm(x * 0.16f, y * 0.02f, 211);
            int fine = (hash2D(x, y, 223) % 9) - 4;
            int base = 76 + static_cast<int>((streak - 0.5f) * 28.0f) + fine;
            setPx(x, y, base + 4, base + 2, base);
        }
    }
    ctx.texMetal = upload256(buf);
}

} // namespace Textures

#endif // PUZZLE_HUNT_TEXTURES_HPP

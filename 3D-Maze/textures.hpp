#ifndef MAZE_TEXTURES_HPP
#define MAZE_TEXTURES_HPP

#include <GL/freeglut.h>
#include <cstdlib>
#include <cstdint>
#include <cmath>
#include <algorithm>
#include "types.hpp"

namespace Textures {

inline unsigned char clampByte(int v) {
    if (v < 0) return 0;
    if (v > 255) return 255;
    return static_cast<unsigned char>(v);
}

// Deterministic hash for procedural noise (unsigned arithmetic to avoid signed overflow UB)
inline int hash2D(int x, int y, int seed) {
    uint32_t n = static_cast<uint32_t>(x) * 374761393u
               + static_cast<uint32_t>(y) * 668265263u
               + static_cast<uint32_t>(seed) * 1442695041u;
    n = (n ^ (n >> 13)) * 1274126177u;
    return static_cast<int>((n ^ (n >> 16)) & 0x7FFFFFFFu);
}

inline float smoothNoise(int x, int y, int seed) {
    int n = hash2D(x, y, seed) & 255;
    return static_cast<float>(n) / 255.0f;
}

inline GLuint uploadTexture128(const unsigned char data[128][128][3]) {
    GLuint texId = 0;
    glGenTextures(1, &texId);
    glBindTexture(GL_TEXTURE_2D, texId);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 128, 128, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
    return texId;
}

inline void generateAll(GameContext& ctx) {
    unsigned char buf[128][128][3];

    // 1. Weathered Ashlar Stone Brick Wall (128x128) with mortar depth & floor-level moss
    for (int y = 0; y < 128; ++y) {
        int row = y / 32;
        int yInBrick = y % 32;
        int xOffset = (row % 2) * 32;

        for (int x = 0; x < 128; ++x) {
            int sx = (x + xOffset) % 128;
            int col = sx / 64;
            int xInBrick = sx % 64;

            bool isMortar = (yInBrick <= 1 || yInBrick >= 30 || xInBrick <= 1 || xInBrick >= 62);
            int fine = (hash2D(x, y, 11) % 19) - 9;
            int med  = (hash2D(x / 3, y / 3, 19) % 17) - 8;
            int brickTint = (hash2D(col, row, 29) % 26) - 13;

            // Dampness & moss near bottom of wall (y near 0)
            float mossFactor = 0.0f;
            if (y < 28) {
                float n = smoothNoise(x / 4, y / 4, 41);
                mossFactor = std::max(0.0f, (1.0f - y / 28.0f) * (0.4f + 0.6f * n));
            }

            if (isMortar) {
                int m = 34 + (fine / 2);
                int r = m;
                int g = m + static_cast<int>(mossFactor * 14.0f);
                int b = m + 3;
                buf[y][x][0] = clampByte(r);
                buf[y][x][1] = clampByte(g);
                buf[y][x][2] = clampByte(b);
            } else {
                // Chiseled bevel around brick edges
                int bevel = 0;
                if (yInBrick == 2 || yInBrick == 3 || xInBrick == 2 || xInBrick == 3) bevel = 14;
                if (yInBrick == 28 || yInBrick == 29 || xInBrick == 60 || xInBrick == 61) bevel = -14;

                int base = 92 + brickTint + fine + med + bevel;
                int r = base + 3 - static_cast<int>(mossFactor * 22.0f);
                int g = base + static_cast<int>(mossFactor * 12.0f);
                int b = base - 5 - static_cast<int>(mossFactor * 18.0f);

                buf[y][x][0] = clampByte(r);
                buf[y][x][1] = clampByte(g);
                buf[y][x][2] = clampByte(b);
            }
        }
    }
    ctx.texWall = uploadTexture128(buf);

    // 2. Dark Flagstone Floor (128x128) with worn stone blocks & damp seams
    for (int y = 0; y < 128; ++y) {
        int row = y / 32;
        int yInTile = y % 32;
        int xOffset = (row % 2) * 16;

        for (int x = 0; x < 128; ++x) {
            int sx = (x + xOffset) % 128;
            int col = sx / 32;
            int xInTile = sx % 32;

            bool isSeam = (yInTile == 0 || yInTile == 31 || xInTile == 0 || xInTile == 31);
            int fine = (hash2D(x, y, 53) % 15) - 7;
            int med  = (hash2D(x / 4, y / 4, 61) % 13) - 6;
            int tileTint = (hash2D(col, row, 71) % 18) - 9;

            if (isSeam) {
                int s = 18 + (fine / 3);
                buf[y][x][0] = clampByte(s);
                buf[y][x][1] = clampByte(s + 2);
                buf[y][x][2] = clampByte(s + 5);
            } else {
                int bevel = (yInTile == 1 || xInTile == 1) ? 7 : ((yInTile == 30 || xInTile == 30) ? -7 : 0);
                int base = 50 + tileTint + fine + med + bevel;
                buf[y][x][0] = clampByte(base - 2);
                buf[y][x][1] = clampByte(base);
                buf[y][x][2] = clampByte(base + 6);
            }
        }
    }
    ctx.texFloor = uploadTexture128(buf);

    // 3. Vaulted Dark Stone Ceiling (128x128) with rib beams
    for (int y = 0; y < 128; ++y) {
        bool isRib = (y < 6 || y >= 122 || (y >= 61 && y <= 66));
        for (int x = 0; x < 128; ++x) {
            int fine = (hash2D(x, y, 97) % 14) - 7;
            int coarse = (hash2D(x / 6, y / 6, 103) % 16) - 8;
            if (isRib) {
                int r = 44 + fine;
                buf[y][x][0] = clampByte(r + 2);
                buf[y][x][1] = clampByte(r);
                buf[y][x][2] = clampByte(r - 2);
            } else {
                int base = 30 + fine + coarse;
                buf[y][x][0] = clampByte(base);
                buf[y][x][1] = clampByte(base + 1);
                buf[y][x][2] = clampByte(base + 5);
            }
        }
    }
    ctx.texCeiling = uploadTexture128(buf);

    // 4. Reinforced Oak & Wrought-Iron Exit Door (128x128)
    for (int y = 0; y < 128; ++y) {
        bool isIronBand = (y >= 20 && y <= 30) || (y >= 96 && y <= 106) || y < 5 || y > 122;
        for (int x = 0; x < 128; ++x) {
            bool isPlankSeam = (x % 24 == 0);
            bool isFrame = (x < 5 || x > 122);
            bool isLockPlate = (x >= 96 && x <= 112 && y >= 54 && y <= 74);

            if (isIronBand || isFrame || isLockPlate) {
                int grain = (hash2D(x, y, 131) % 12) - 6;
                bool isRivet = ((y == 25 || y == 101) && (x % 24 == 12));
                bool isKeyhole = (x >= 103 && x <= 105 && y >= 60 && y <= 68);
                if (isKeyhole) {
                    buf[y][x][0] = 10;
                    buf[y][x][1] = 10;
                    buf[y][x][2] = 12;
                } else {
                    int metal = (isRivet ? 128 : (isLockPlate ? 82 : 54)) + grain;
                    buf[y][x][0] = clampByte(metal + (isLockPlate ? 18 : 0));
                    buf[y][x][1] = clampByte(metal + (isLockPlate ? 10 : 2));
                    buf[y][x][2] = clampByte(metal + 4);
                }
            } else if (isPlankSeam) {
                buf[y][x][0] = 28;
                buf[y][x][1] = 18;
                buf[y][x][2] = 10;
            } else {
                int plankTint = (hash2D(x / 24, 0, 151) % 20) - 10;
                int streak = (hash2D(x, y / 10, 173) % 20) - 10;
                int fine = (hash2D(x, y, 191) % 8) - 4;
                int r = 102 + plankTint + streak + fine;
                int g = 62 + (plankTint * 2 / 3) + (streak * 2 / 3) + fine;
                int b = 30 + (plankTint / 3) + (streak / 3);
                buf[y][x][0] = clampByte(r);
                buf[y][x][1] = clampByte(g);
                buf[y][x][2] = clampByte(b);
            }
        }
    }
    ctx.texDoor = uploadTexture128(buf);
}

} // namespace Textures

#endif // MAZE_TEXTURES_HPP

#ifndef MAZE_GENERATOR_HPP
#define MAZE_GENERATOR_HPP

#include <vector>
#include <queue>
#include <stack>
#include <algorithm>
#include <random>
#include <cmath>
#include <ctime>
#include "types.hpp"

namespace Maze {

struct Coord {
    int r;
    int c;
};

inline bool isWalkableCell(int cellType, bool exitUnlocked) {
    if (cellType == CELL_WALL) return false;
    if (cellType == CELL_EXIT && !exitUnlocked) return false;
    return true;
}

inline void generateLevel(GameContext& ctx, int levelIndex) {
    if (levelIndex < 0) levelIndex = 0;
    if (levelIndex > 2) levelIndex = 2;

    ctx.currentLevel = levelIndex;
    const LevelConfig& cfg = LEVEL_CONFIGS[levelIndex];
    ctx.rows = cfg.rows;
    ctx.cols = cfg.cols;
    ctx.timeRemaining = cfg.timeLimitSeconds;
    ctx.levelTimeElapsed = 0.0f;

    ctx.grid.assign(ctx.rows, std::vector<int>(ctx.cols, CELL_WALL));
    ctx.explored.assign(ctx.rows, std::vector<bool>(ctx.cols, false));
    ctx.keys.clear();
    ctx.torches.clear();
    ctx.breadcrumbs.clear();
    ctx.keysCollected = 0;
    ctx.exitUnlocked = false;
    ctx.doorOpenProgress = 0.0f;
    ctx.promptText.clear();
    ctx.promptTimer = 0.0f;
    ctx.stamina = 1.0f;
    ctx.isSprinting = false;
    ctx.sonarCooldown = 0.0f;
    ctx.sonarActiveTimer = 0.0f;
    ctx.screenFlashAlpha = 0.0f;

    // Seed RNG
    static std::mt19937 rng(static_cast<unsigned int>(std::time(nullptr)));

    // Recursive Backtracker (DFS) starting at (1, 1)
    std::stack<Coord> dfsStack;
    ctx.grid[1][1] = CELL_FLOOR;
    dfsStack.push({1, 1});

    const int dr[4] = { -2, 2, 0, 0 };
    const int dc[4] = { 0, 0, -2, 2 };

    while (!dfsStack.empty()) {
        Coord cur = dfsStack.top();
        std::vector<int> dirs = { 0, 1, 2, 3 };
        std::shuffle(dirs.begin(), dirs.end(), rng);

        bool carved = false;
        for (int d : dirs) {
            int nr = cur.r + dr[d];
            int nc = cur.c + dc[d];
            if (nr > 0 && nr < ctx.rows - 1 && nc > 0 && nc < ctx.cols - 1) {
                if (ctx.grid[nr][nc] == CELL_WALL) {
                    ctx.grid[cur.r + dr[d] / 2][cur.c + dc[d] / 2] = CELL_FLOOR;
                    ctx.grid[nr][nc] = CELL_FLOOR;
                    dfsStack.push({nr, nc});
                    carved = true;
                    break;
                }
            }
        }
        if (!carved) {
            dfsStack.pop();
        }
    }

    // Mark start position
    ctx.grid[1][1] = CELL_START;

    // BFS from (1, 1) to compute shortest path distances
    std::vector<std::vector<int>> dist(ctx.rows, std::vector<int>(ctx.cols, -1));
    std::queue<Coord> q;
    dist[1][1] = 0;
    q.push({1, 1});

    const int nDr[4] = { -1, 1, 0, 0 };
    const int nDc[4] = { 0, 0, -1, 1 };

    while (!q.empty()) {
        Coord cur = q.front();
        q.pop();
        for (int i = 0; i < 4; ++i) {
            int nr = cur.r + nDr[i];
            int nc = cur.c + nDc[i];
            if (nr >= 0 && nr < ctx.rows && nc >= 0 && nc < ctx.cols) {
                if (ctx.grid[nr][nc] != CELL_WALL && dist[nr][nc] == -1) {
                    dist[nr][nc] = dist[cur.r][cur.c] + 1;
                    q.push({nr, nc});
                }
            }
        }
    }

    // Place Exit Door (3) on the outer perimeter adjacent to the farthest reachable inner cell
    int bestExitDist = -1;
    int bestExitR = ctx.rows - 1;
    int bestExitC = ctx.cols - 2;
    int exitAdjR = ctx.rows - 2;
    int exitAdjC = ctx.cols - 2;

    for (int r = 0; r < ctx.rows; ++r) {
        for (int c = 0; c < ctx.cols; ++c) {
            bool isPerimeter = (r == 0 || r == ctx.rows - 1 || c == 0 || c == ctx.cols - 1);
            bool isCorner = (r == 0 || r == ctx.rows - 1) && (c == 0 || c == ctx.cols - 1);
            if (!isPerimeter || isCorner) continue;

            for (int i = 0; i < 4; ++i) {
                int ir = r + nDr[i];
                int ic = c + nDc[i];
                if (ir > 0 && ir < ctx.rows - 1 && ic > 0 && ic < ctx.cols - 1) {
                    if (dist[ir][ic] > bestExitDist) {
                        bestExitDist = dist[ir][ic];
                        bestExitR = r;
                        bestExitC = c;
                        exitAdjR = ir;
                        exitAdjC = ic;
                    }
                }
            }
        }
    }

    ctx.exitRow = bestExitR;
    ctx.exitCol = bestExitC;
    ctx.exitHorizontal = (bestExitR == 0 || bestExitR == ctx.rows - 1);
    ctx.grid[bestExitR][bestExitC] = CELL_EXIT;

    // Gather dead-ends and distant floor cells for placing 3 Keys (4)
    std::vector<Coord> deadEnds;
    std::vector<Coord> fallbackCells;

    for (int r = 1; r < ctx.rows - 1; ++r) {
        for (int c = 1; c < ctx.cols - 1; ++c) {
            if (r == 1 && c == 1) continue;
            if (r == exitAdjR && c == exitAdjC) continue;
            if (ctx.grid[r][c] != CELL_FLOOR || dist[r][c] < 3) continue;

            int openNeighbors = 0;
            for (int i = 0; i < 4; ++i) {
                int nr = r + nDr[i];
                int nc = c + nDc[i];
                if (ctx.grid[nr][nc] != CELL_WALL && ctx.grid[nr][nc] != CELL_EXIT) {
                    openNeighbors++;
                }
            }
            if (openNeighbors == 1) {
                deadEnds.push_back({r, c});
            } else {
                fallbackCells.push_back({r, c});
            }
        }
    }

    // Sort candidates by BFS distance descending
    auto byDistDesc = [&dist](const Coord& a, const Coord& b) {
        return dist[a.r][a.c] > dist[b.r][b.c];
    };
    std::sort(deadEnds.begin(), deadEnds.end(), byDistDesc);
    std::sort(fallbackCells.begin(), fallbackCells.end(), byDistDesc);

    // Combine dead-ends first, then fallback cells
    std::vector<Coord> candidates = deadEnds;
    candidates.insert(candidates.end(), fallbackCells.begin(), fallbackCells.end());

    // Pick 3 well-separated key locations
    std::vector<Coord> chosenKeys;
    int minSpacing = std::max(3, ctx.rows / 4);

    for (int pass = 0; pass < 2 && static_cast<int>(chosenKeys.size()) < TOTAL_KEYS; ++pass) {
        int requiredSpacing = (pass == 0) ? minSpacing : 1;
        for (const Coord& cand : candidates) {
            if (static_cast<int>(chosenKeys.size()) >= TOTAL_KEYS) break;
            bool tooClose = false;
            for (const Coord& k : chosenKeys) {
                int manhattan = std::abs(cand.r - k.r) + std::abs(cand.c - k.c);
                if (manhattan < requiredSpacing) {
                    tooClose = true;
                    break;
                }
            }
            if (!tooClose) {
                chosenKeys.push_back(cand);
            }
        }
    }

    for (const Coord& k : chosenKeys) {
        ctx.grid[k.r][k.c] = CELL_KEY;
        KeyItem item;
        item.row = k.r;
        item.col = k.c;
        item.x = (k.c + 0.5f) * CELL_SIZE;
        item.z = (k.r + 0.5f) * CELL_SIZE;
        item.collected = false;
        ctx.keys.push_back(item);
    }

    // Place Torch Sconces (5) along corridors mounted on adjacent walls
    for (int r = 1; r < ctx.rows - 1; ++r) {
        for (int c = 1; c < ctx.cols - 1; ++c) {
            if (ctx.grid[r][c] != CELL_FLOOR) continue;
            if ((r == 1 && c == 1) || (r == exitAdjR && c == exitAdjC)) continue;

            // Keep torches spaced out
            bool nearTorch = false;
            for (const TorchItem& t : ctx.torches) {
                if (std::abs(t.row - r) + std::abs(t.col - c) < 4) {
                    nearTorch = true;
                    break;
                }
            }
            if (nearTorch) continue;

            // Find an adjacent wall to mount the sconce
            int wDirR = 0, wDirC = 0;
            bool foundWall = false;
            for (int i = 0; i < 4; ++i) {
                int wr = r + nDr[i];
                int wc = c + nDc[i];
                if (ctx.grid[wr][wc] == CELL_WALL) {
                    wDirR = nDr[i];
                    wDirC = nDc[i];
                    foundWall = true;
                    break;
                }
            }

            if (foundWall && ((r + c) % 2 == 0)) {
                ctx.grid[r][c] = CELL_TORCH;
                TorchItem torch;
                torch.row = r;
                torch.col = c;
                torch.x = (c + 0.5f) * CELL_SIZE;
                torch.z = (r + 0.5f) * CELL_SIZE;
                torch.wallDirRow = wDirR;
                torch.wallDirCol = wDirC;
                ctx.torches.push_back(torch);
            }
        }
    }

    // Position player at start cell (1, 1) and face down the open corridor
    ctx.playerX = 1.5f * CELL_SIZE;
    ctx.playerZ = 1.5f * CELL_SIZE;
    ctx.lastAutoCrumbX = ctx.playerX;
    ctx.lastAutoCrumbZ = ctx.playerZ;
    ctx.pitch = 0.0f;
    ctx.bobTimer = 0.0f;
    ctx.bobOffset = 0.0f;
    ctx.isMoving = false;

    if (ctx.grid[1][2] != CELL_WALL) {
        ctx.yaw = 90.0f;  // Face +X (East)
    } else if (ctx.grid[2][1] != CELL_WALL) {
        ctx.yaw = 180.0f; // Face +Z (South)
    } else {
        ctx.yaw = 0.0f;
    }

    // Reveal initial area around start on minimap
    for (int r = 0; r <= 2; ++r) {
        for (int c = 0; c <= 2; ++c) {
            if (r < ctx.rows && c < ctx.cols) {
                ctx.explored[r][c] = true;
            }
        }
    }
}

} // namespace Maze

#endif // MAZE_GENERATOR_HPP

#ifndef SOLVER_H
#define SOLVER_H

#include <stddef.h>
#include <stdint.h>
#include "config.h"

#define ASSERT(c) do { \
    if ((c)) break; \
    fprintf(stderr, "%s:%d: Assertion \"%s\" failed\n", __FILE__, __LINE__, #c); \
    abort(); \
} while (0) 

typedef struct {
    uint8_t cells[GRID_WIDTH][GRID_WIDTH];
} Grid;

typedef struct {
    uint8_t tiles[GRID_WIDTH]; // GRID_WIDTH is also the number of total tiles
} Solution;

typedef struct {
    Grid grid;
    Solution sol[SOL_CAP];
    Solution cur;
    uint8_t tiles[GRID_MAX_CELL];
    size_t sol_size;
    char* chunk;
    uint64_t solution_count;
    uint32_t id;
    uint32_t batch;
} Context;

void save_bytes(const uint8_t* restrict const byte_arr, const size_t size, const char* restrict const filename);
int grid_place_tile(Context* restrict ctx, const uint32_t x, const uint32_t y, const uint32_t width);
void grid_remove_tile(Context* restrict ctx, const uint32_t x, const uint32_t y, const uint32_t width);
void grid_solve_explicit(Context* restrict ctx, const uint32_t start_i, const uint32_t start_j, const size_t depth);
#define grid_solve(ctx) grid_solve_explicit((ctx), 0, 0, 0)

#endif

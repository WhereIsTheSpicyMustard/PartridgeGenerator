#ifndef SOLVER_H
#define SOLVER_H

#include <stddef.h>
#include <stdint.h>

#define GRID_MAX_CELL 8
#define SOL_CAP 256

#define GRID_WIDTH ((GRID_MAX_CELL * (GRID_MAX_CELL + 1)) >> 1)

#define ASSERT(c) do { \
    if ((c)) break; \
    fprintf(stderr, "%s:%d: Assertion \"%s\" failed\n", __FILE__, __LINE__, #c); \
    abort(); \
} while (0) 

#define FILE_NAME_SIZE 19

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
    uint32_t batch;
    uint8_t id;
} Context;

void file_name_generate(char file_name[static restrict FILE_NAME_SIZE], const uint8_t id, const uint32_t batch);
int save_bytes(const uint8_t* restrict const byte_arr, const size_t size, const char* restrict const filename);
int grid_place_tile(Context* restrict ctx, const uint32_t x, const uint32_t y, const uint32_t width);
void grid_remove_tile(Context* restrict ctx, const uint32_t x, const uint32_t y, const uint32_t width);
int grid_solve_explicit(Context* restrict ctx, const uint32_t start_i, const uint32_t start_j, const size_t depth);
#define grid_solve(ctx) grid_solve_explicit((ctx), 0, 0, 0)

#endif

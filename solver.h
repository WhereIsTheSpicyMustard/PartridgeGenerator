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
    uint64_t row_mask[GRID_WIDTH];
    Solution cur;
    uint32_t tiles[GRID_MAX_CELL];
    char file_name[FILE_NAME_SIZE];
    size_t sol_size;
    uint32_t solution_count;
    uint32_t id;
} Context;

void context_clear(Context* restrict ctx);
void save_bytes(const uint8_t* restrict const byte_arr, const size_t size, const char* restrict const file_name);
int place_tile(Context* restrict ctx, const uint32_t x, const uint32_t y, const uint32_t width);
void remove_tile(Context* restrict ctx, const uint32_t x, const uint32_t y, const uint32_t width);
void solve(Context* restrict ctx, const uint32_t start_i, const uint32_t start_j, const size_t depth);

static const char hex[] = "0123456789abcdef";
static inline void file_name_set_batch(char* file_name, const uint64_t batch)
{
    for (uint32_t i = 0; i < 8; ++i)
        file_name[i + 2 * START_TILE_COUNT + 4] = hex[(batch >> (4 * (7 - i))) & 0xf];
}

#endif

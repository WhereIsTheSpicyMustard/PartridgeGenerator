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
    uint8_t tiles[TILE_COUNT]; 
} Solution;

typedef struct {
    Solution sol[SOL_CAP];
    Solution cur;
    uint32_t height[GRID_WIDTH];
    uint32_t tiles[MAX_TILE];
    size_t sol_size;
    char* file_name;
    uint64_t solution_count;
    uint32_t id;
    uint32_t batch;
} Context;

void save_bytes(const uint8_t* restrict const byte_arr, const size_t size, const char* restrict const file_name);
int grid_place_tile(Context* restrict ctx, const uint32_t tile_index, const uint32_t tile_width, const uint32_t row_width);
void grid_remove_tile(Context* restrict ctx, const uint32_t tile_index, const uint32_t tile_width, const uint32_t row_width);
void grid_solve(Context* restrict ctx, const uint32_t i, const uint32_t row_width);

static const char hex[] = "0123456789abcdef";
static inline void file_name_set_batch(char* restrict file_name, const uint64_t batch)
{
    for (uint32_t i = 0; i < 8; ++i)
        file_name[i + 2 * START_TILE_COUNT + 4] = hex[(batch >> (4 * (7 - i))) & 0xf];
}

#endif

#include "solver.h"
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <unistd.h>

static_assert((GRID_MAX_CELL) <= 255);
static_assert((GRID_MAX_CELL) >= 8);

static inline size_t safe_mul(const size_t a, const size_t b)
{
    if ((a <= (SIZE_MAX / b))) return a * b;
    fprintf(stderr, "safe_mul failed\n"); 
    abort(); 
    return 0;
}

int grid_place_tile(Context* restrict ctx, const uint32_t x, const uint32_t y, const uint32_t width)
{
    assert(ctx != NULL);
    assert(width != 0);
    assert(width <= GRID_MAX_CELL);
    assert(x < GRID_WIDTH);
    assert(y < GRID_WIDTH);

    if ((x + width - 1) >= GRID_WIDTH || ((y + width - 1) >= GRID_WIDTH))
        return 1;
    if (ctx->tiles[width - 1] >= width)
        return 2;

    for (uint32_t i = x; i < x + width; ++i)
        for (uint32_t j = y; j < y + width; ++j)
            if (ctx->grid.cells[i][j] != 0) return 1;

    for (uint32_t i = x; i < x + width; ++i)
        for (uint32_t j = y; j < y + width; ++j)
            ctx->grid.cells[i][j] = (uint8_t)width;
    ++(ctx->tiles[width - 1]);

    return 0;
}

void grid_remove_tile(Context* restrict ctx, const uint32_t x, const uint32_t y, const uint32_t width)
{
    assert(ctx != NULL);
    assert(width != 0);
    assert(width <= GRID_MAX_CELL);
    assert(ctx->tiles[width - 1] != 0);

    for (uint32_t i = x; i < x + width; ++i)
        for (uint32_t j = y; j < y + width; ++j) {
            assert(i < GRID_WIDTH);
            assert(j < GRID_WIDTH);
            assert(ctx->grid.cells[i][j] == (uint8_t)width);
            ctx->grid.cells[i][j] = 0;
        }
    --(ctx->tiles[width - 1]);
}

static int grid_solve_explicit(Context* restrict ctx, const uint32_t start_i, const uint32_t start_j, const size_t depth)
{
    for (uint32_t i = start_i; i < GRID_WIDTH; ++i)
        for (uint32_t j = ((i == start_i) ? start_j : 0); j < GRID_WIDTH; ++j) {
             if (ctx->grid.cells[i][j] != 0)
                 continue;

             for (uint32_t w = 1; w <= GRID_MAX_CELL; ++w) {
                 const int err = grid_place_tile(ctx, i, j, w);
                 if (err == 1) return 0; // no point in trying larger tiles
                 if (err == 2) continue;

                 assert(depth < GRID_WIDTH);
                 ctx->cur.tiles[depth] = (uint8_t)w;
                 if (grid_solve_internal(ctx, i, j, depth + 1))
                     return 1;
                 grid_remove_tile(ctx, i, j, w);
             }

             return 0;
        }


    ctx->sol[ctx->sol_size] = ctx->cur;
    ++(ctx->sol_size);

    // grid is solved here
    if (ctx->sol_size >= SOL_CAP) {
        // save solutions here?
        ctx->sol_size = 0;
    }
        
    return 0;
}




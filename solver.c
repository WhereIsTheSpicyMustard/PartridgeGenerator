#include "solver.h"
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include "config.h"

void context_clear(Context* restrict ctx)
{
    memset(&(ctx->grid), 0, sizeof(Grid));
    memset(&(ctx->cur), 0, sizeof(Solution));
    memset(ctx->tiles, 0, sizeof(ctx->tiles));
}

void save_bytes(const uint8_t* restrict const byte_arr, const size_t size, const char* restrict const file_name)
{
    ASSERT(byte_arr != NULL);
    ASSERT(file_name != NULL);
    ASSERT(size != 0);

    FILE* fp = fopen(file_name, "wb");
    ASSERT(fp != NULL);

    ASSERT(fwrite(byte_arr, 1, size, fp) == size);

    ASSERT(0 == fclose(fp));
}

int place_tile(Context* restrict ctx, const uint32_t x, const uint32_t y, const uint32_t width)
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

void remove_tile(Context* restrict ctx, const uint32_t x, const uint32_t y, const uint32_t width)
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

void solve(Context* restrict ctx, const uint32_t start_i, const uint32_t start_j, const size_t depth)
{
    for (uint32_t i = start_i; i < GRID_WIDTH; ++i)
        for (uint32_t j = ((i == start_i) ? start_j : 0); j < GRID_WIDTH; ++j) {
             if (ctx->grid.cells[i][j] != 0)
                 continue;

             for (uint32_t w = 
                     (uint32_t)(1 + (i <= 1 || i >= GRID_WIDTH - 2 || j <= 1 || j >= GRID_WIDTH - 2));
                     w <= GRID_MAX_CELL; ++w) 
             {
                 if (0)
                     continue;

                 const int err = place_tile(ctx, i, j, w);
                 if (err == 1) return; // no point in trying larger tiles
                 if (err == 2) continue;

                 assert(depth < GRID_WIDTH);
                 ctx->cur.tiles[depth] = (uint8_t)w;
                 solve(ctx, i, j + w, depth + 1);
                 remove_tile(ctx, i, j, w);
             }

             return;
        }

    // grid is solved here
    ctx->sol[ctx->sol_size] = ctx->cur;
    ++(ctx->sol_size);
    ++(ctx->solution_count);

    if (ctx->sol_size >= SOL_CAP) {
        file_name_set_batch(ctx->file_name, ctx->solution_count);
        save_bytes((uint8_t*)&(ctx->sol), ctx->sol_size * sizeof(Solution), ctx->file_name);
        ctx->sol_size = 0;
    }
}



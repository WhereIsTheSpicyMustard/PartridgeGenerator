#include "solver.h"
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include "config.h"


void save_bytes(const uint8_t* restrict const byte_arr, const size_t size, const char* restrict const filename)
{
    ASSERT(byte_arr != NULL);
    ASSERT(filename != NULL);
    ASSERT(size != 0);

    FILE* fp = fopen(filename, "wb");
    ASSERT(fp != NULL);

    ASSERT(fwrite(byte_arr, 1, size, fp) == size);

    ASSERT(0 == fclose(fp));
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

void grid_solve_explicit(Context* restrict ctx, const uint32_t start_i, const uint32_t start_j, const size_t depth)
{
    static const char hex[] = "0123456789abcdef";

    for (uint32_t i = start_i; i < GRID_WIDTH; ++i)
        for (uint32_t j = ((i == start_i) ? start_j : 0); j < GRID_WIDTH; ++j) {
             if (ctx->grid.cells[i][j] != 0)
                 continue;

             for (uint32_t w = 1; w <= GRID_MAX_CELL; ++w) {
                 const int err = grid_place_tile(ctx, i, j, w);
                 if (err == 1) return; // no point in trying larger tiles
                 if (err == 2) continue;

                 assert(depth < GRID_WIDTH);
                 ctx->cur.tiles[depth] = (uint8_t)w;
                 grid_solve_explicit(ctx, i, j, depth + 1);
                 grid_remove_tile(ctx, i, j, w);
             }

             return;
        }

    // grid is solved here
    ctx->sol[ctx->sol_size] = ctx->cur;
    ++(ctx->sol_size);
    ++(ctx->solution_count);

    if (ctx->sol_size >= SOL_CAP) {
        save_bytes((uint8_t*)&(ctx->sol), ctx->sol_size * sizeof(Solution), ctx->chunk);
        ctx->sol_size = 0;
        for (uint32_t i = 0; i < 8; ++i)
            ctx->chunk[i + 2 * START_TILE_COUNT + 4] = hex[(ctx->batch >> (4 * i)) & 0xf];
        fprintf(stdout, "Batch %u of chunk %s saved\n", ctx->batch, ctx->chunk);
        ++(ctx->batch);
    }
}




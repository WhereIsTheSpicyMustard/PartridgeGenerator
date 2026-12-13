#include "solver.h"
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include "config.h"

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

int grid_place_tile(Context* restrict ctx, const uint32_t i, const uint32_t tile_width, const uint32_t row_width)
{
    assert(ctx != NULL);
    assert(tile_width != 0);
    assert(tile_width <= MAX_TILE);
    assert(i < TILE_COUNT);
    assert(row_width < GRID_WIDTH);
    assert(tile_width + row_width <= GRID_WIDTH);

    if (ctx->tiles[tile_width - 1] >= tile_width) // out of tiles
        return 1;
    ctx->cur.tiles[i] = (uint8_t)tile_width;
    ++(ctx->tiles[tile_width - 1]);
    return 0;
}

void grid_remove_tile(Context* restrict ctx, const uint32_t i)
{
    assert(ctx != NULL);
    assert(i < TILE_COUNT);

    const uint8_t tile_width = ctx->cur.tiles[i];

    assert(tile_width != 0);
    assert(ctx->tiles[tile_width - 1] != 0);

    --(ctx->tiles[tile_width - 1]);
    ctx->cur.tiles[i] = 0;
}

#define min(a, b) (((a) < (b)) ? (a) : (b))

void grid_solve(Context* restrict ctx, const uint32_t i, const uint32_t row_width)
{
    assert(ctx != NULL);
    assert(row_width < GRID_WIDTH);
    assert(i <= TILE_COUNT);

    if (i == TILE_COUNT) { // grid is solved here 
        ctx->sol[ctx->sol_size] = ctx->cur;
        ++(ctx->sol_size);
        ++(ctx->solution_count);
        ASSERT(ctx->solution_count < 100);

        if (ctx->sol_size >= SOL_CAP) {
            file_name_set_batch(ctx->file_name, ctx->batch);
            save_bytes((uint8_t*)&(ctx->sol), ctx->sol_size * sizeof(Solution), ctx->file_name);
            ctx->sol_size = 0;
            fprintf(stdout, "Batch %u of chunk %s saved\n", ctx->batch, ctx->file_name);
            ++(ctx->batch);
        }

        return;
    }

    for (uint32_t tile_width = min(GRID_WIDTH - row_width, MAX_TILE); tile_width != 0; --tile_width) {
        if (grid_place_tile(ctx, i, tile_width, row_width))
            continue;
        grid_solve(ctx, i + 1, (row_width + tile_width == GRID_WIDTH) ? 0 : (row_width + tile_width));
        grid_remove_tile(ctx, i);
    }
}



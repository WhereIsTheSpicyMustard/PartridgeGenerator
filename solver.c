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

int grid_place_tile(Context* restrict ctx, const uint32_t tile_index, const uint32_t tile_width, const uint32_t row_width)
{
    assert(ctx != NULL);
    assert(tile_width != 0);
    assert(tile_width <= MAX_TILE);
    assert(tile_index < TILE_COUNT);
    assert(row_width < GRID_WIDTH);
    assert(tile_width + row_width <= GRID_WIDTH);

    if (ctx->tiles[tile_width - 1] >= tile_width) // out of tiles
        return 1;

    for (
            uint32_t i = row_width,
            start_height = ctx->height[row_width];
            i < tile_width + row_width; ++i
        ) {
        if (start_height != ctx->height[i])
            return 1;
        if ((tile_width + ctx->height[i]) > GRID_WIDTH) 
            return 1;
    }
    for (uint32_t i = row_width; i < tile_width + row_width; ++i) 
        ctx->height[i] += tile_width;

    ctx->cur.tiles[tile_index] = (uint8_t)tile_width;
    ++(ctx->tiles[tile_width - 1]);

    return 0;
}

void grid_remove_tile(Context* restrict ctx, const uint32_t tile_index, const uint32_t tile_width, const uint32_t row_width)
{
    assert(ctx != NULL);
    assert(tile_index < TILE_COUNT);
    assert(tile_width != 0);
    assert(ctx->tiles[tile_width - 1] != 0);

    --(ctx->tiles[tile_width - 1]);
    ctx->cur.tiles[tile_index] = 0;

    for (uint32_t i = row_width; i < tile_width + row_width; ++i) 
        ctx->height[i] -= tile_width;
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
        uint32_t new_row_width = row_width + tile_width;
        if (new_row_width == GRID_WIDTH)
            new_row_width = 0;
        grid_solve(ctx, i + 1, new_row_width);
        grid_remove_tile(ctx, i, tile_width, new_row_width);
    }
}



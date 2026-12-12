#include "solver.h"
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>

static_assert((GRID_MAX_CELL) <= 255);
static_assert((GRID_MAX_CELL) >= 8);

void file_name_generate(char file_name[static restrict FILE_NAME_SIZE], const uint8_t id, const uint32_t batch)
{
    static const char hex[] = "0123456789abcdef";
    const uint8_t grid = (uint8_t)GRID_MAX_CELL;

    file_name[0]  = hex[(grid >> 4) & 0x0Fu];
    file_name[1]  = hex[grid & 0x0Fu];
    file_name[2]  = '-';
    file_name[3]  = hex[(id >> 4) & 0x0Fu];
    file_name[4]  = hex[id & 0x0Fu];
    file_name[5]  = '-';
    file_name[6]  = hex[(batch >> 28) & 0x0Fu];
    file_name[7]  = hex[(batch >> 24) & 0x0Fu];
    file_name[8]  = hex[(batch >> 20) & 0x0Fu];
    file_name[9]  = hex[(batch >> 16) & 0x0Fu];
    file_name[10] = hex[(batch >> 12) & 0x0Fu];
    file_name[11] = hex[(batch >> 8) & 0x0Fu];
    file_name[12] = hex[(batch >> 4) & 0x0Fu];
    file_name[13] = hex[batch & 0x0Fu];
    file_name[14] = '.';
    file_name[15] = 'b';
    file_name[16] = 'i';
    file_name[17] = 'n';
    file_name[18] = '\0';
}

int save_bytes(const uint8_t* restrict const byte_arr, const size_t size, const char* restrict const filename)
{
    if (byte_arr == NULL || filename == NULL) return 1;
    if (size == 0) return 0;

    FILE* fp = fopen(filename, "wb");
    if (fp == NULL) return 1;

    if (fwrite(byte_arr, 1, size, fp) != size) {
        fclose(fp);
        return 1;
    }

    fclose(fp);
    return 0;
}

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

int grid_solve_explicit(Context* restrict ctx, const uint32_t start_i, const uint32_t start_j, const size_t depth)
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
                 if (grid_solve_explicit(ctx, i, j, depth + 1))
                     return 1;
                 grid_remove_tile(ctx, i, j, w);
             }

             return 0;
        }


    // grid is solved here
    ctx->sol[ctx->sol_size] = ctx->cur;
    ++(ctx->sol_size);

    if (ctx->sol_size >= SOL_CAP) {
        char file_name[FILE_NAME_SIZE];
        file_name_generate(file_name, ctx->id, ctx->batch);
        if (save_bytes((uint8_t*)&(ctx->sol), ctx->sol_size * sizeof(Solution), file_name))
            abort();
        ctx->sol_size = 0;
        fprintf(stdout, "Batch %02x-%02x-%08x saved\n", GRID_MAX_CELL, ctx->id, ctx->batch);
        ++(ctx->batch);
    }
        
    return 0;
}




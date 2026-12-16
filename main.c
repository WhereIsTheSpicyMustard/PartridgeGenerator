/* TODO
   - optimize solve function
*/
#include <stdint.h>
#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <stdlib.h>
#include <pthread.h>
#include <stdatomic.h>
#include "solver.h"

#include "config.h"

static Context ctx_arr[THREAD_COUNT] = {0};

static void* worker(void* arg)
{
    (void)arg;

    static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
    static pthread_mutex_t mutex_id = PTHREAD_MUTEX_INITIALIZER;
    static uint32_t start_tiles[START_TILE_COUNT] = {0};
    static uint32_t thread_id = 0;

    pthread_mutex_lock(&mutex_id);
    const uint32_t id = thread_id++;
    fprintf(stdout, "Starting thread %u\n", id);
    pthread_mutex_unlock(&mutex_id);

    Context* ctx = ctx_arr + id;
    uint32_t start_tiles_local[START_TILE_COUNT] = {0};

    memset(ctx, 0, sizeof(Context));
    ctx->id = id;

    ctx->file_name[FILE_NAME_SIZE - 1] = '\0';
    ctx->file_name[FILE_NAME_SIZE - 2] = 'n';
    ctx->file_name[FILE_NAME_SIZE - 3] = 'i';
    ctx->file_name[FILE_NAME_SIZE - 4] = 'b';
    ctx->file_name[FILE_NAME_SIZE - 5] = '.';
    ctx->file_name[FILE_NAME_SIZE - 14] = '-';
    ctx->file_name[2] = '-';
    ctx->file_name[1] = hex[GRID_MAX_CELL & 0xf];
    ctx->file_name[0] = hex[(GRID_MAX_CELL >> 4) & 0xf];

    while (1) {
next:
        context_clear(ctx); // clears grid, tiles, cur solution,

        // set starting tiles
        pthread_mutex_lock(&mutex);
        {
            if (start_tiles[START_TILE_COUNT - 1] >= GRID_MAX_CELL) {
                pthread_mutex_unlock(&mutex);
                fprintf(stdout, "Stopping thread %u\n", id);
                return NULL; // end of search
            }

            memcpy(start_tiles_local, start_tiles, sizeof(start_tiles));

            for (uint32_t i = 0; i < START_TILE_COUNT; ++i) {
                ++(start_tiles[i]);
                if (start_tiles[i] < GRID_MAX_CELL)
                    break;
                if (i == START_TILE_COUNT - 1) 
                    break;
                start_tiles[i] = 0;
            }
        }
        pthread_mutex_unlock(&mutex);

        
        for (uint32_t x = 0, i = 0; x < GRID_WIDTH && i < START_TILE_COUNT; ++x)
            for (uint32_t y = 0; y < GRID_WIDTH; ++y) {
                if (ctx->grid.cells[x][y] != 0)
                    continue;
                if (place_tile(ctx, x, y, start_tiles_local[i] + 1)) 
                    goto next;
                ctx->cur.tiles[i] = (uint8_t)(start_tiles_local[i] + 1);
            }

        // gen file name
        for (uint32_t i = 0; i < START_TILE_COUNT; ++i) {
            ctx->file_name[2 * i + 3] = hex[(start_tiles_local[START_TILE_COUNT - i - 1] >> 4) & 0xf];
            ctx->file_name[2 * i + 4] = hex[start_tiles_local[START_TILE_COUNT - i - 1] & 0xf];
        }
        file_name_set_batch(ctx->file_name, ctx->solution_count);

        fprintf(stdout, "Chunk %s started on thread: %u\n", ctx->file_name, id);
        solve(ctx, 0, 0, START_TILE_COUNT);
        fprintf(stdout, "Chunk %s completed on thread %u\n", ctx->file_name, id);
    }
}

int main(void)
{
#ifdef PRINT_DEBUG
    printf("thread count: %d\n", THREAD_COUNT);
    printf("grid max cell: %d\n", GRID_MAX_CELL);
    printf("solution cap: %d\n", SOL_CAP);
    printf("start tile count: %d\n", START_TILE_COUNT);
    printf("file name size: %d\n", FILE_NAME_SIZE);
    printf("size of context: %zu\n", sizeof(Context));
    printf("size of solution: %zu\n", sizeof(Solution));
    printf("size of grid: %zu\n", sizeof(Grid));
    return 0;
#endif

#if THREAD_COUNT > 1
    static pthread_t threads[THREAD_COUNT - 1];

    for (uint32_t i = 0; i < THREAD_COUNT - 1; ++i) 
        ASSERT(0 == pthread_create(threads + i, NULL, worker, NULL));
#endif

    worker(NULL);

#if THREAD_COUNT > 1
    for (uint32_t i = 0; i < THREAD_COUNT - 1; ++i) 
        ASSERT(0 == pthread_join(threads[i], NULL));
#endif

    {
        uint32_t solution_count = 0;
        for (uint32_t i = 0; i < THREAD_COUNT; ++i) {
            solution_count += ctx_arr[i].solution_count;
            if (ctx_arr[i].sol_size == 0)
                continue;
            file_name_set_batch(ctx_arr[i].file_name, ctx_arr[i].solution_count);
            save_bytes((uint8_t*)&(ctx_arr[i].sol), ctx_arr[i].sol_size * sizeof(Solution), ctx_arr[i].file_name);
            ctx_arr[i].sol_size = 0;
            ++(ctx_arr[i].solution_count);
        }

        printf("Number of Solutions: %u\n", solution_count);
    }
    return 0;
}

/* TODO
*/
#include <stdint.h>
#include <inttypes.h>
#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <stdlib.h>
#include <pthread.h>
#include <stdatomic.h>
#include "solver.h"

#include "config.h"

static atomic_uint_fast64_t solution_count = 0;

static void* worker(void* arg)
{
    (void)arg;

    static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
    static pthread_mutex_t mutex_id = PTHREAD_MUTEX_INITIALIZER;
    static Context ctx_arr[THREAD_COUNT];
    static uint32_t start_tiles[START_TILE_COUNT] = {0};
    static uint32_t thread_id = 0;

    pthread_mutex_lock(&mutex_id);
    const uint32_t id = thread_id++;
    fprintf(stdout, "Starting thread %u\n", id);
    pthread_mutex_unlock(&mutex_id);

    Context* ctx = ctx_arr + id;
    uint32_t start_tiles_local[START_TILE_COUNT] = {0};
    char file_name[FILE_NAME_SIZE] = {
        [FILE_NAME_SIZE - 1] = '\0',
        [FILE_NAME_SIZE - 2] = 'n',
        [FILE_NAME_SIZE - 3] = 'i',
        [FILE_NAME_SIZE - 4] = 'b',
        [FILE_NAME_SIZE - 5] = '.',
        [FILE_NAME_SIZE - 14] = '-',
        [2] = '-',
        [1] = hex[MAX_TILE & 0xf],
        [0] = hex[(MAX_TILE >> 4) & 0xf]
    };

    while (1) {
next:
        memset(ctx, 0, sizeof(Context));
        ctx->id = id;
        ctx->file_name = file_name;

        // set starting tiles
        pthread_mutex_lock(&mutex);
        {
            if (start_tiles[START_TILE_COUNT - 1] >= MAX_TILE) {
                pthread_mutex_unlock(&mutex);
                fprintf(stdout, "Stopping thread %d\n", id);
                return NULL; // end of search
            }

            memcpy(start_tiles_local, start_tiles, sizeof(start_tiles));

            for (uint32_t i = 0; i < START_TILE_COUNT; ++i) {
                ++(start_tiles[i]);
                if (start_tiles[i] < MAX_TILE)
                    break;
                if (i == START_TILE_COUNT - 1) 
                    break;
                start_tiles[i] = 0;
            }
        }
        pthread_mutex_unlock(&mutex);

        {
            uint32_t row_width = 0;
            for (uint32_t i = 0; i < START_TILE_COUNT; ++i) {
                if (grid_place_tile(ctx, i, start_tiles_local[i] + 1, row_width)) 
                    goto next;
                row_width += start_tiles_local[i] + 1;
                if (row_width > GRID_WIDTH) 
                    goto next;
                if (row_width == GRID_WIDTH) 
                    row_width = 0;
            }

            // gen file name
            for (uint32_t i = 0; i < START_TILE_COUNT; ++i) {
                file_name[2 * i + 3] = hex[(start_tiles_local[START_TILE_COUNT - i - 1] >> 4) & 0xf];
                file_name[2 * i + 4] = hex[start_tiles_local[START_TILE_COUNT - i - 1] & 0xf];
            }
            file_name_set_batch(ctx->file_name, ctx->batch);
            fprintf(stdout, "Chunk %s started on thread: %u\n", file_name, id);

            grid_solve(ctx, START_TILE_COUNT, row_width);
            atomic_fetch_add_explicit(&solution_count, ctx->solution_count, memory_order_relaxed);
        }

        file_name_set_batch(ctx->file_name, ctx->batch);

        if (ctx->sol_size != 0) 
            save_bytes((uint8_t*)&(ctx->sol), ctx->sol_size * sizeof(Solution), file_name);

        fprintf(stdout, "Chunk %s completed on thread %u\n", file_name, id);
    }
}

int main(void)
{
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

    printf("Number of Solutions: %" PRIu64 "\n", atomic_load(&solution_count));
    return 0;
}

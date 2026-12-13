/* TODO
   - make chunks more granular to accomodate more threads
   - proper save and resume progress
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


static atomic_uint_fast64_t solution_count = 0;

static void* worker(void* arg)
{
    static const char hex[] = "0123456789abcdef";
    static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
    static uint32_t start_tiles[START_TILE_COUNT] = {0};
    static Context ctx_arr[THREAD_COUNT];

    const uint32_t id = *((uint32_t*)arg);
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
        [1] = hex[GRID_MAX_CELL & 0xf],
        [0] = hex[(GRID_MAX_CELL >> 4) & 0xf]
    };

    while (1) {
next:
        memset(ctx, 0, sizeof(Context));
        ctx->id = id;
        ctx->chunk = file_name;

        // set starting tiles
        pthread_mutex_lock(&mutex);
        {
            if (start_tiles[START_TILE_COUNT - 1] >= GRID_MAX_CELL) {
                pthread_mutex_unlock(&mutex);
                fprintf(stdout, "Stopping thread %d\n", id);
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

        for (uint32_t i = 0, offset = 0; i < START_TILE_COUNT; ++i) {
            if (grid_place_tile(ctx, 0, offset, start_tiles_local[i] + 1)) 
                goto next;
            offset += start_tiles_local[i] + 1;
            ctx->cur.tiles[i] = (uint8_t)(start_tiles_local[i] + 1);
        }

        // gen file name
        for (uint32_t i = 0; i < START_TILE_COUNT; ++i) {
            file_name[2 * i + 3] = hex[(start_tiles_local[START_TILE_COUNT - i - 1] >> 4) & 0xf];
            file_name[2 * i + 4] = hex[start_tiles_local[START_TILE_COUNT - i - 1] & 0xf];
        }
        for (uint32_t i = 0; i < 8; ++i)
            ctx->chunk[i + 2 * START_TILE_COUNT + 4] = hex[(ctx->batch >> (4 * i)) & 0xf];
        fprintf(stdout, "Chunk %s started on thread: %u\n", file_name, id);

        grid_solve_explicit(ctx, 0, 0, START_TILE_COUNT);
        atomic_fetch_add_explicit(&solution_count, ctx->solution_count, memory_order_relaxed);

        if (ctx->sol_size != 0) {
            save_bytes((uint8_t*)&(ctx->sol), ctx->sol_size * sizeof(Solution), file_name);
            fprintf(stdout, "File %s saved\n", file_name);
        }

        fprintf(stdout, "Chunk %s completed on thread %u\n", file_name, id);
    }
}

int main(void)
{
    static uint32_t thread_ids[THREAD_COUNT] = {0};

#if THREAD_COUNT > 1
    static pthread_t threads[THREAD_COUNT];

    for (uint32_t i = 1; i < THREAD_COUNT; ++i) {
        thread_ids[i] = i;
        fprintf(stdout, "Starting thread %u\n", i);
        ASSERT(0 == pthread_create(threads + i, NULL, worker, thread_ids + i));
    }
#endif

    fprintf(stdout, "Starting thread 0\n");
    worker(thread_ids);

#if THREAD_COUNT > 1
    for (uint32_t i = 1; i < THREAD_COUNT; ++i) {
        ASSERT(0 == pthread_join(threads[i], NULL));
    }
#endif

    printf("Number of Solutions: %llu\n", solution_count);
    return 0;
}

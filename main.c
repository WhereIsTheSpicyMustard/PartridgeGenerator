/* TODO
   - make chunks more granular to accomodate more threads
   - make a cleaner way to terminate threads
   - proper save and resume progress
*/
#include <stdint.h>
#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <stdlib.h>
#include <pthread.h>
#include "solver.h"

#define THREAD_COUNT 8

// main thread is counted in THREAD_COUNT
static_assert(THREAD_COUNT <= 256); 
static_assert(THREAD_COUNT >= 1);

static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

static uint32_t start_tile_1 = 1;
static uint32_t start_tile_2 = 2;

static void* worker(void* arg)
{
    const uint8_t this_id = *((uint8_t*)arg);
    Context ctx;
    uint32_t batch = 0;
    uint32_t local_start_tile_1;
    uint32_t local_start_tile_2;

    while (1) {
        memset(&ctx, 0, sizeof(Context));
        ctx.id = this_id;
        ctx.batch = batch;

        // set starting tiles
        pthread_mutex_lock(&mutex);
        {
            if (start_tile_1 > GRID_MAX_CELL) {
                pthread_mutex_unlock(&mutex);
                fprintf(stdout, "Stopping thread %d\n", this_id);
                return NULL; // end of search
            }

            local_start_tile_1 = start_tile_1;
            local_start_tile_2 = start_tile_2;

            ++start_tile_2;

            if (start_tile_2 > GRID_MAX_CELL) {
                start_tile_2 = 1;
                ++start_tile_1;
            }
        }
        pthread_mutex_unlock(&mutex);

        if (
                grid_place_tile(&ctx, 0, 0, local_start_tile_1) != 0 ||
                grid_place_tile(&ctx, 0, local_start_tile_1, local_start_tile_2) != 0)
            continue;
        ctx.cur.tiles[0] = (uint8_t)local_start_tile_1;
        ctx.cur.tiles[1] = (uint8_t)local_start_tile_2;
        fprintf(stdout, "Chunk %02x%02x   started on thread %u\n", local_start_tile_1, local_start_tile_2, this_id);

        grid_solve_explicit(&ctx, 0, 0, 2);

        if (ctx.sol_size != 0) {
            char file_name[FILE_NAME_SIZE];
            file_name_generate(file_name, this_id, ctx.batch);
            ASSERT(0 == save_bytes((uint8_t*)&(ctx.sol), ctx.sol_size * sizeof(Solution), file_name));
            fprintf(stdout, "Batch %02x-%02x-%08x saved\n", GRID_MAX_CELL, ctx.id, ctx.batch);
            ++(ctx.batch);
        }

        batch = ctx.batch;
        fprintf(stdout, "Chunk %02x%02x completed on thread %u\n", local_start_tile_1, local_start_tile_2, this_id);
    }
}

int main(void)
{
    static uint8_t thread_ids[THREAD_COUNT];
    thread_ids[THREAD_COUNT - 1] = THREAD_COUNT - 1;

#if THREAD_COUNT > 1
    static pthread_t threads[THREAD_COUNT - 1];

    for (uint32_t i = 0; i < THREAD_COUNT - 1; ++i) {
        thread_ids[i] = (uint8_t)i;
        if (0 != pthread_create(threads + i, NULL, worker, thread_ids + i)) {
            fprintf(stderr, "Failed to create thread %u\n", i);
            return 1;
        }
        fprintf(stdout, "Starting thread %u\n", i);
    }
#endif

    fprintf(stdout, "Starting thread %d\n", thread_ids[THREAD_COUNT - 1]);
    worker(thread_ids + THREAD_COUNT - 1);

#if THREAD_COUNT > 1
    for (uint32_t i = 0; i < THREAD_COUNT - 1; ++i) {
        if (0 != pthread_join(threads[i], NULL)) {
            fprintf(stderr, "Failed to join thread %u\n", i);
            return 1;
        }
    }
#endif

    printf("done\n");
    return 0;
}

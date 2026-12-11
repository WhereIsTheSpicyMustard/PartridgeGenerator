/*
   - make solve save every n solutions
        - add solutions to global solution count
        - save solutions to file
        - reset ctx.sol_size = 0
        - ctx.sol can be a fixed array of size n, no realloc needed




*/
#include <stdint.h>
#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <pthread.h>
#include "solver.h"

#define THREAD_COUNT 4

static pthread_mutex_t m1 = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t m2 = PTHREAD_MUTEX_INITIALIZER;
static uint32_t thread_count = 0;

static uint32_t start_tile_1 = 1;
static uint32_t start_tile_2 = 2;

static void* worker(void* arg)
{
    (void)arg;

    Context ctx;

    pthread_mutex_lock(&m1);
    const uint32_t thread_id = thread_count;
    ++thread_count;
    pthread_mutex_unlock(&m1);

    while (1) {
        memset(&ctx, 0, sizeof(Context));

        // set starting tiles
        pthread_mutex_lock(&m2);
        if (start_tile_1 > GRID_MAX_CELL) {
            pthread_mutex_unlock(&m2);
            return NULL;
        }

        grid_place_tile(&ctx, 0, 0, start_tile_1);
        grid_place_tile(&ctx, 0, start_tile_1, start_tile_2);

        ++start_tile_2;
        if (start_tile_2 > GRID_MAX_CELL) {
            start_tile_2 = 1;
            ++start_tile_1;
        }

        pthread_mutex_unlock(&m2);

        grid_solve(&ctx);
    }
}

int main(void)
{
    Context ctx = {0};
    grid_solve(&ctx);

    printf("Number of solutions: %zu\n", ctx.sol_size);

    return 0;
}

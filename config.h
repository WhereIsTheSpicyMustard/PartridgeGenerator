#ifndef CONFIG_H
#define CONFIG_H

#include <assert.h>

#define THREAD_COUNT 8
#define MAX_TILE 8
#define SOL_CAP 256
#define START_TILE_COUNT 3
#define FILE_NAME_SIZE (START_TILE_COUNT * 2 + 4 + 3 + 9 + 1)
// 4: .bin
// 3: xx- (MAX_TILE)
// 9: -xxxxxxxx (batch number)
// 1: \0
#define GRID_WIDTH ((MAX_TILE * (MAX_TILE + 1)) >> 1)
#define TILE_COUNT GRID_WIDTH

// main thread is counted in THREAD_COUNT
static_assert((THREAD_COUNT) <= 256); 
static_assert((THREAD_COUNT) >= 1);
static_assert((START_TILE_COUNT) >= 1);
static_assert((START_TILE_COUNT) <= 6);
static_assert((MAX_TILE) <= 255);
static_assert((MAX_TILE) >= 1);

#endif

#ifndef CONFIG_H
#define CONFIG_H

#include <assert.h>

#define THREAD_COUNT 8
#define GRID_MAX_CELL 8
#define SOL_CAP 1024
#define START_TILE_COUNT 5
#define FILE_NAME_SIZE (START_TILE_COUNT * 2 + 4 + 3 + 9 + 1)
// 4: .bin
// 3: xx- (GRID_MAX_CELL)
// 9: -xxxxxxxx (batch number)
// 1: \0
#define GRID_WIDTH ((GRID_MAX_CELL * (GRID_MAX_CELL + 1)) >> 1)

// main thread is counted in THREAD_COUNT
static_assert(THREAD_COUNT <= 256); 
static_assert(THREAD_COUNT >= 1);
static_assert(START_TILE_COUNT >= 1);
static_assert(START_TILE_COUNT <= 8);
static_assert((GRID_MAX_CELL) <= 255);
static_assert((GRID_MAX_CELL) >= 1);
static_assert((GRID_WIDTH) <= 64);

#endif

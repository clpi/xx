#ifndef CORE_MAP_H
#define CORE_MAP_H

#include "game.h"

typedef struct { int x, y, w, h; } room_t;

void map_generate(game_t *g);
int map_is_blocking(tile_t t);
int map_in_bounds(int x, int y);

#endif /* CORE_MAP_H */


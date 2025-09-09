#include "map.h"
#include "util.h"
#include <string.h>

static void carve_room(game_t *g, room_t r) {
    for (int y = r.y; y < r.y + r.h; y++) {
        for (int x = r.x; x < r.x + r.w; x++) {
            if (x <= 0 || x >= MAP_W - 1 || y <= 0 || y >= MAP_H - 1) continue;
            g->map[y][x].type = TILE_FLOOR;
        }
    }
}

static void carve_hall_h(game_t *g, int x1, int x2, int y) {
    if (x2 < x1) { int t = x1; x1 = x2; x2 = t; }
    for (int x = x1; x <= x2; x++) {
        if (x <= 0 || x >= MAP_W - 1 || y <= 0 || y >= MAP_H - 1) continue;
        g->map[y][x].type = TILE_FLOOR;
    }
}

static void carve_hall_v(game_t *g, int y1, int y2, int x) {
    if (y2 < y1) { int t = y1; y1 = y2; y2 = t; }
    for (int y = y1; y <= y2; y++) {
        if (x <= 0 || x >= MAP_W - 1 || y <= 0 || y >= MAP_H - 1) continue;
        g->map[y][x].type = TILE_FLOOR;
    }
}

static int rooms_intersect(room_t a, room_t b) {
    return !(a.x + a.w <= b.x || b.x + b.w <= a.x ||
             a.y + a.h <= b.y || b.y + b.h <= a.y);
}

void map_generate(game_t *g) {
    /* fill with walls */
    for (int y = 0; y < MAP_H; y++) {
        for (int x = 0; x < MAP_W; x++) {
            g->map[y][x].type = TILE_WALL;
        }
    }

    room_t rooms[32];
    int room_count = 0;
    int max_rooms = 12;

    for (int i = 0; i < max_rooms; i++) {
        room_t r;
        r.w = rand_int(5, 11);
        r.h = rand_int(4, 8);
        r.x = rand_int(1, MAP_W - r.w - 2);
        r.y = rand_int(1, MAP_H - r.h - 2);

        int intersects = 0;
        for (int j = 0; j < room_count; j++) {
            if (rooms_intersect(r, rooms[j])) { intersects = 1; break; }
        }
        if (intersects) continue;

        carve_room(g, r);
        if (room_count > 0) {
            room_t prev = rooms[room_count - 1];
            int x1 = r.x + r.w / 2;
            int y1 = r.y + r.h / 2;
            int x2 = prev.x + prev.w / 2;
            int y2 = prev.y + prev.h / 2;
            if (rand_int(0, 1)) {
                carve_hall_h(g, x2, x1, y2);
                carve_hall_v(g, y2, y1, x1);
            } else {
                carve_hall_v(g, y2, y1, x2);
                carve_hall_h(g, x2, x1, y1);
            }
        }
        rooms[room_count++] = r;
    }

    /* add some doors around room edges */
    for (int i = 0; i < room_count; i++) {
        room_t r = rooms[i];
        int x = rand_int(r.x + 1, r.x + r.w - 2);
        int y = r.y;
        if (g->map[y][x].type == TILE_WALL) g->map[y][x].type = (rand_int(0, 9) == 0 ? TILE_DOOR_LOCKED : TILE_DOOR_CLOSED);
        x = rand_int(r.x + 1, r.x + r.w - 2);
        y = r.y + r.h - 1;
        if (g->map[y][x].type == TILE_WALL) g->map[y][x].type = (rand_int(0, 9) == 0 ? TILE_DOOR_LOCKED : TILE_DOOR_CLOSED);
    }
}

int map_in_bounds(int x, int y) { return x >= 0 && x < MAP_W && y >= 0 && y < MAP_H; }

int map_is_blocking(tile_t t) {
    return (t.type == TILE_WALL || t.type == TILE_DOOR_CLOSED || t.type == TILE_DOOR_LOCKED);
}

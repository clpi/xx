#ifndef CORE_GAME_H
#define CORE_GAME_H

#include <stdbool.h>

#define MAP_W 64
#define MAP_H 24
#define MAX_ENTITIES 256
#define LOG_LINES 4

typedef enum {
    TILE_WALL = 0,
    TILE_FLOOR,
    TILE_DOOR_CLOSED,
    TILE_DOOR_OPEN,
    TILE_DOOR_LOCKED
} tile_type_t;

typedef struct {
    tile_type_t type;
} tile_t;

typedef enum {
    ENT_PLAYER = 1,
    ENT_ENEMY,
    ENT_NPC,
    ENT_GATE,
    ENT_ITEM,
    ENT_CHEST,
    ENT_SWITCH,
    ENT_TRAP
} ent_type_t;

typedef enum {
    ITEM_NONE = 0,
    ITEM_POTION,
    ITEM_BOMB,
    ITEM_KEY,
    ITEM_SIGIL
} item_type_t;

typedef struct dialogue_node dialogue_node_t;

typedef struct {
    item_type_t items[12];
    int prices[12];
    int count;
} vendor_t;

typedef struct {
    ent_type_t type;
    int id;
    int x, y;
    char glyph;
    int color; /* ANSI 256 color index or -1 for default */
    int alive;
    int state; /* generic state for interactables */

    /* combat */
    int hp, hp_max, atk;

    /* item */
    item_type_t item;

    /* npc */
    dialogue_node_t *dialogue;
    vendor_t shop; /* if count>0, acts as vendor */

    char name[32];
} entity_t;

typedef struct {
    item_type_t items[26];
    int count;
    int selected;
} inventory_t;

typedef enum {
    MODE_GAMEPLAY = 0,
    MODE_INVENTORY,
    MODE_DIALOGUE,
    MODE_SKILLS,
    MODE_SHOP
} game_mode_t;

typedef enum {
    PLOT_NONE = 0,
    PLOT_INTRO,
    PLOT_FIND_SIGIL,
    PLOT_OPEN_GATE,
    PLOT_VICTORY
} plot_state_t;

typedef struct {
    tile_t map[MAP_H][MAP_W];
    unsigned char seen[MAP_H][MAP_W];
    entity_t ents[MAX_ENTITIES];
    int ent_count;
    int player_index;
    inventory_t inv;
    game_mode_t mode;
    dialogue_node_t *active_dialogue;
    /* xp/level */
    int level;
    int xp;
    int xp_to_next;
    int skill_points;
    int gold;
    unsigned int skills_unlocked_mask; /* bitset for skills */
    /* shop UI state */
    int active_vendor_idx;
    int shop_sel_vendor;
    int shop_sel_inv;
    /* plot */
    plot_state_t plot;
    char log[LOG_LINES][96];
} game_t;

void game_init(game_t *g);
void game_loop(game_t *g);
void game_shutdown(game_t *g);

/* helpers */
void game_log(game_t *g, const char *fmt, ...);

#endif /* CORE_GAME_H */

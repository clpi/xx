#include "game.h"
#include "dialogue.h"
#include "skills.h"
#include "input.h"
#include "map.h"
#include "util.h"
#include "ui/render.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static void log_shift(char logbuf[LOG_LINES][96]) {
    for (int i = 0; i < LOG_LINES - 1; i++) {
        strcpy(logbuf[i], logbuf[i + 1]);
    }
    logbuf[LOG_LINES - 1][0] = '\0';
}

void game_log(game_t *g, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    log_shift(g->log);
    vsnprintf(g->log[LOG_LINES - 1], sizeof(g->log[0]), fmt, ap);
    va_end(ap);
}

static int entity_at(const game_t *g, int x, int y) {
    for (int i = 0; i < g->ent_count; i++) {
        if (!g->ents[i].alive) continue;
        if (g->ents[i].x == x && g->ents[i].y == y) return i;
    }
    return -1;
}

static int can_walk(const game_t *g, int x, int y) {
    if (!map_in_bounds(x, y)) return 0;
    if (map_is_blocking(g->map[y][x])) return 0;
    /* allow stepping onto items/NPCs; block enemies and player */
    int idx = entity_at(g, x, y);
    if (idx >= 0) {
        ent_type_t t = g->ents[idx].type;
        if (t == ENT_ENEMY || t == ENT_PLAYER) return 0;
    }
    return 1;
}

static void place_entity(game_t *g, entity_t e) {
    if (g->ent_count >= MAX_ENTITIES) return;
    g->ents[g->ent_count++] = e;
}

static void add_enemy(game_t *g, int x, int y) {
    entity_t e = {0};
    e.type = ENT_ENEMY;
    e.id = g->ent_count;
    e.x = x; e.y = y;
    e.glyph = 'e';
    e.color = 203;
    e.alive = 1;
    e.hp_max = 12; e.hp = 12; e.atk = 4;
    snprintf(e.name, sizeof(e.name), "Gloomling");
    place_entity(g, e);
}

static void add_npc(game_t *g, int x, int y) {
    entity_t e = {0};
    e.type = ENT_NPC;
    e.id = g->ent_count;
    e.x = x; e.y = y;
    e.glyph = 'N';
    e.color = 117;
    e.alive = 1;
    /* 1/3 vendors, rest wanderers */
    if (rand_int(0, 2) == 0) {
        snprintf(e.name, sizeof(e.name), "Trader");
        e.shop.count = 0;
        /* stock some wares */
        int n = rand_int(2, 5);
        for (int i = 0; i < n; i++) {
            item_type_t it = (rand_int(0, 3) == 0) ? ITEM_BOMB : ITEM_POTION;
            if (rand_int(0, 9) == 0) it = ITEM_KEY;
            e.shop.items[e.shop.count] = it;
            e.shop.prices[e.shop.count] = (it == ITEM_POTION ? 12 : (it == ITEM_BOMB ? 20 : 35));
            e.shop.count++;
        }
        /* rare sigil */
        if (rand_int(0, 24) == 0 && e.shop.count < 12) {
            e.shop.items[e.shop.count] = ITEM_SIGIL;
            e.shop.prices[e.shop.count] = 80;
            e.shop.count++;
        }
        e.dialogue = dialogue_generate();
    } else {
        snprintf(e.name, sizeof(e.name), "Wanderer");
        e.dialogue = dialogue_generate();
    }
    place_entity(g, e);
}

static void add_item(game_t *g, int x, int y, item_type_t it) {
    entity_t e = {0};
    e.type = ENT_ITEM;
    e.id = g->ent_count;
    e.x = x; e.y = y;
    e.glyph = '*';
    e.color = (it == ITEM_POTION) ? 84 : (it == ITEM_BOMB ? 208 : (it == ITEM_SIGIL ? 203 : 226));
    e.alive = 1;
    e.item = it;
    snprintf(e.name, sizeof(e.name),
             it == ITEM_POTION ? "Potion" : (it == ITEM_BOMB ? "Bomb" : (it == ITEM_KEY ? "Key" : "Ember Sigil")));
    place_entity(g, e);
}

static void add_chest(game_t *g, int x, int y) {
    entity_t e = {0};
    e.type = ENT_CHEST;
    e.id = g->ent_count;
    e.x = x; e.y = y;
    e.glyph = 'C';
    e.color = 178;
    e.alive = 1;
    e.state = 0; /* closed */
    snprintf(e.name, sizeof(e.name), "Chest");
    /* preload a random item */
    int r = rand_int(0, 9);
    if (r < 4) e.item = ITEM_POTION;
    else if (r < 7) e.item = ITEM_BOMB;
    else if (r < 9) e.item = ITEM_KEY;
    else e.item = ITEM_SIGIL; /* rare */
    place_entity(g, e);
}

static void add_switch(game_t *g, int x, int y) {
    entity_t e = {0};
    e.type = ENT_SWITCH;
    e.id = g->ent_count;
    e.x = x; e.y = y;
    e.glyph = '=';
    e.color = 184;
    e.alive = 1;
    e.state = 0; /* off */
    snprintf(e.name, sizeof(e.name), "Lever");
    place_entity(g, e);
}

static void add_trap(game_t *g, int x, int y) {
    entity_t e = {0};
    e.type = ENT_TRAP;
    e.id = g->ent_count;
    e.x = x; e.y = y;
    e.glyph = '^';
    e.color = 160;
    e.alive = 1;
    e.state = 0; /* hidden until triggered */
    snprintf(e.name, sizeof(e.name), "Spikes");
    place_entity(g, e);
}

static void add_gate(game_t *g, int x, int y) {
    entity_t e = (entity_t){0};
    e.type = ENT_GATE;
    e.id = g->ent_count;
    e.x = x; e.y = y;
    e.glyph = '>';
    e.color = 213;
    e.alive = 1;
    snprintf(e.name, sizeof(e.name), "Gate");
    place_entity(g, e);
}

static void place_player(game_t *g) {
    for (int y = 1; y < MAP_H - 1; y++) {
        for (int x = 1; x < MAP_W - 1; x++) {
            if (g->map[y][x].type == TILE_FLOOR) {
                entity_t p = {0};
                p.type = ENT_PLAYER;
                p.id = 0;
                p.x = x; p.y = y;
                p.glyph = '@'; p.color = 51; p.alive = 1;
                p.hp_max = 24; p.hp = 24; p.atk = 6;
                snprintf(p.name, sizeof(p.name), "You");
                g->player_index = g->ent_count;
                place_entity(g, p);
                return;
            }
        }
    }
}

static void scatter_things(game_t *g) {
    int tries = 400;
    while (tries--) {
        int x = rand_int(1, MAP_W - 2);
        int y = rand_int(1, MAP_H - 2);
        if (g->map[y][x].type != TILE_FLOOR) continue;
        if (entity_at(g, x, y) >= 0) continue;
        int r = rand_int(0, 100);
        if (r < 6) add_enemy(g, x, y);
        else if (r < 9) add_npc(g, x, y);
        else if (r < 14) add_item(g, x, y, ITEM_POTION);
        else if (r < 17) add_item(g, x, y, ITEM_BOMB);
        else if (r < 19) add_item(g, x, y, ITEM_KEY);
        else if (r < 21) add_chest(g, x, y);
        else if (r < 24) add_switch(g, x, y);
        else if (r < 26) add_trap(g, x, y);
    }
    /* place a single gate somewhere far to the right */
    for (int y = MAP_H - 2; y >= 1; y--) {
        for (int x = MAP_W - 2; x >= MAP_W / 2; x--) {
            if (g->map[y][x].type == TILE_FLOOR && entity_at(g, x, y) < 0) { add_gate(g, x, y); return; }
        }
    }
}

static void try_open_door(game_t *g, int nx, int ny) {
    if (!map_in_bounds(nx, ny)) return;
    tile_t *t = &g->map[ny][nx];
    if (t->type == TILE_DOOR_CLOSED) {
        t->type = TILE_DOOR_OPEN;
        game_log(g, "You open the door.");
    } else if (t->type == TILE_DOOR_LOCKED) {
        /* try to consume a key */
        for (int i = 0; i < g->inv.count; i++) {
            if (g->inv.items[i] == ITEM_KEY) {
                /* remove key */
                for (int j = i; j < g->inv.count - 1; j++) g->inv.items[j] = g->inv.items[j + 1];
                g->inv.count--;
                if (g->inv.selected >= g->inv.count) g->inv.selected = g->inv.count - 1;
                t->type = TILE_DOOR_OPEN;
                game_log(g, "You unlock and open the door.");
                return;
            }
        }
        game_log(g, "The door is locked. You need a key.");
    }
}

static void pick_up(game_t *g) {
    entity_t *p = &g->ents[g->player_index];
    int idx = entity_at(g, p->x, p->y);
    if (idx >= 0 && g->ents[idx].type == ENT_ITEM) {
        if (g->inv.count < 26) {
            item_type_t it = g->ents[idx].item;
            g->inv.items[g->inv.count++] = it;
            game_log(g, "Picked up %s.", g->ents[idx].name);
            g->ents[idx].alive = 0;
            if (it == ITEM_SIGIL) { g->plot = PLOT_OPEN_GATE; game_log(g, "The sigil warms in your hand."); }
        } else {
            game_log(g, "Inventory full.");
        }
    } else {
        game_log(g, "Nothing to pick up.");
    }
}

static void enemy_ai(game_t *g) {
    const entity_t *p = &g->ents[g->player_index];
    for (int i = 0; i < g->ent_count; i++) {
        entity_t *e = &g->ents[i];
        if (!e->alive || e->type != ENT_ENEMY) continue;
        int dx = p->x - e->x;
        int dy = p->y - e->y;
        int dist2 = dx * dx + dy * dy;
        if (dist2 <= 2) {
            /* attack if adjacent */
            if ((dx >= -1 && dx <= 1) && (dy >= -1 && dy <= 1) && (dx || dy)) {
                int dmg = rand_int(1, e->atk);
                game_log(g, "%s hits you for %d.", e->name, dmg);
                ((entity_t *)p)->hp -= dmg;
                if (((entity_t *)p)->hp <= 0) {
                    ((entity_t *)p)->hp = 0;
                    game_log(g, "You died.");
                }
                continue;
            }
        }
        /* simple chase */
        int mx = (dx == 0) ? 0 : (dx > 0 ? 1 : -1);
        int my = (dy == 0) ? 0 : (dy > 0 ? 1 : -1);
        int nx = e->x + (rand_int(0, 1) ? mx : 0);
        int ny = e->y + (rand_int(0, 1) ? my : 0);
        if (can_walk(g, nx, ny)) { e->x = nx; e->y = ny; }
    }
}

static void attack_adjacent(game_t *g) {
    entity_t *p = &g->ents[g->player_index];
    for (int dy = -1; dy <= 1; dy++) {
        for (int dx = -1; dx <= 1; dx++) {
            if (dx == 0 && dy == 0) continue;
            int nx = p->x + dx, ny = p->y + dy;
            int idx = entity_at(g, nx, ny);
            if (idx >= 0 && g->ents[idx].type == ENT_ENEMY) {
                int min_d = 1 + ( (g->skills_unlocked_mask & (1u << SKILL_SWIFT)) ? 1 : 0 );
                int dmg = rand_int(min_d, p->atk);
                g->ents[idx].hp -= dmg;
                game_log(g, "You hit %s for %d.", g->ents[idx].name, dmg);
                if (g->ents[idx].hp <= 0) {
                    g->ents[idx].alive = 0;
                    game_log(g, "%s dies.", g->ents[idx].name);
                    /* rewards */
                    g->xp += 10; g->gold += rand_int(1, 5);
                    if (g->skills_unlocked_mask & (1u << SKILL_SURVIVOR)) {
                        p->hp += 2; if (p->hp > p->hp_max) p->hp = p->hp_max;
                    }
                }
                return;
            }
        }
    }
    game_log(g, "No enemy adjacent.");
}

static void use_item(game_t *g, int idx) {
    if (idx < 0 || idx >= g->inv.count) return;
    item_type_t it = g->inv.items[idx];
    entity_t *p = &g->ents[g->player_index];
    switch (it) {
    case ITEM_POTION:
        p->hp += 10; if (p->hp > p->hp_max) p->hp = p->hp_max;
        game_log(g, "You drink a potion.");
        break;
    case ITEM_BOMB: {
        game_log(g, "You light a bomb!");
        int bonus = (g->skills_unlocked_mask & (1u << SKILL_BOMBER)) ? 3 : 0;
        for (int i = 0; i < g->ent_count; i++) {
            entity_t *e = &g->ents[i];
            if (!e->alive || e->type != ENT_ENEMY) continue;
            int dx = abs(e->x - p->x); int dy = abs(e->y - p->y);
            if (dx <= 1 && dy <= 1) {
                e->hp -= (8 + bonus);
                if (e->hp <= 0) { e->alive = 0; game_log(g, "%s explodes.", e->name); g->xp += 10; g->gold += rand_int(1, 5); }
            }
        }
        break; }
    case ITEM_KEY:
        game_log(g, "A simple key. Perhaps a door nearby.");
        break;
    case ITEM_SIGIL:
        game_log(g, "A burning sigil etched in iron.");
        break;
    default: break;
    }
    /* remove item */
    for (int i = idx; i < g->inv.count - 1; i++) g->inv.items[i] = g->inv.items[i + 1];
    g->inv.count--;
    if (g->inv.selected >= g->inv.count) g->inv.selected = g->inv.count - 1;
}

static void drop_item(game_t *g, int idx) {
    if (idx < 0 || idx >= g->inv.count) return;
    entity_t *p = &g->ents[g->player_index];
    if (entity_at(g, p->x, p->y) >= 0) { game_log(g, "Can't drop here."); return; }
    item_type_t it = g->inv.items[idx];
    add_item(g, p->x, p->y, it);
    for (int i = idx; i < g->inv.count - 1; i++) g->inv.items[i] = g->inv.items[i + 1];
    g->inv.count--;
    if (g->inv.selected >= g->inv.count) g->inv.selected = g->inv.count - 1;
    game_log(g, "Dropped item.");
}

static void talk(game_t *g) {
    entity_t *p = &g->ents[g->player_index];
    int idx = entity_at(g, p->x, p->y);
    if (idx < 0 || g->ents[idx].type != ENT_NPC) {
        /* try adjacent */
        for (int dy = -1; dy <= 1; dy++) {
            for (int dx = -1; dx <= 1; dx++) {
                if (dx == 0 && dy == 0) continue;
                int nx = p->x + dx, ny = p->y + dy;
                int j = entity_at(g, nx, ny);
                if (j >= 0 && g->ents[j].type == ENT_NPC) { idx = j; break; }
            }
        }
    }
    if (idx >= 0 && g->ents[idx].type == ENT_NPC) {
        if (g->ents[idx].shop.count > 0) {
            g->active_vendor_idx = idx;
            g->shop_sel_vendor = 0;
            g->shop_sel_inv = 0;
            g->mode = MODE_SHOP;
            game_log(g, "%s shows their wares.", g->ents[idx].name);
        } else {
            g->active_dialogue = g->ents[idx].dialogue;
            g->mode = MODE_DIALOGUE;
            game_log(g, "You speak with %s.", g->ents[idx].name);
            if (g->plot == PLOT_INTRO) { g->plot = PLOT_FIND_SIGIL; game_log(g, "They whisper: seek the Ember Sigil."); }
        }
    } else {
        game_log(g, "No one to talk to.");
    }
}

void game_init(game_t *g) {
    memset(g, 0, sizeof(*g));
    srand((unsigned int)time(NULL));
    g->mode = MODE_GAMEPLAY;
    strcpy(g->log[LOG_LINES - 1], "Welcome to the Ember Tunnels.");
    g->level = 1; g->xp = 0; g->xp_to_next = 30; g->skill_points = 0; g->gold = 10;
    g->skills_unlocked_mask = 0;
    g->active_vendor_idx = -1;
    g->plot = PLOT_INTRO;
    map_generate(g);
    place_player(g);
    scatter_things(g);
}

static void lever_toggle_area(game_t *g, int cx, int cy, int radius) {
    for (int y = cy - radius; y <= cy + radius; y++) {
        for (int x = cx - radius; x <= cx + radius; x++) {
            if (!map_in_bounds(x, y)) continue;
            tile_t *t = &g->map[y][x];
            if (t->type == TILE_DOOR_CLOSED || t->type == TILE_DOOR_LOCKED) t->type = TILE_DOOR_OPEN;
        }
    }
}

static void interact(game_t *g) {
    entity_t *p = &g->ents[g->player_index];
    /* check current and cardinal adjacent tiles */
    int dxs[5] = {0, 1, -1, 0, 0};
    int dys[5] = {0, 0, 0, 1, -1};
    for (int k = 0; k < 5; k++) {
        int tx = p->x + dxs[k], ty = p->y + dys[k];
        int idx = entity_at(g, tx, ty);
        if (idx < 0) continue;
        entity_t *e = &g->ents[idx];
        if (!e->alive) continue;
        if (e->type == ENT_CHEST) {
            if (e->state == 0) {
                if (g->inv.count < 26) {
                    item_type_t it = e->item;
                    g->inv.items[g->inv.count++] = it;
                    const char *nm = (it == ITEM_POTION ? "Potion" : (it == ITEM_BOMB ? "Bomb" : (it == ITEM_KEY ? "Key" : "Ember Sigil")));
                    game_log(g, "You open the chest: %s.", nm);
                    e->state = 1; e->item = ITEM_NONE; e->glyph = 'c'; e->color = 137;
                    if (it == ITEM_SIGIL) { g->plot = PLOT_OPEN_GATE; game_log(g, "A sigil hums softly."); }
                } else {
                    game_log(g, "Your pack is full.");
                }
            } else {
                game_log(g, "The chest is empty.");
            }
            return;
        } else if (e->type == ENT_SWITCH) {
            e->state = !e->state;
            e->color = e->state ? 226 : 184;
            lever_toggle_area(g, e->x, e->y, 6);
            game_log(g, "You flip the lever. You hear mechanisms move.");
            return;
        } else if (e->type == ENT_GATE) {
            /* require sigil to win */
            int has = 0;
            for (int i = 0; i < g->inv.count; i++) if (g->inv.items[i] == ITEM_SIGIL) { has = 1; break; }
            if (has) {
                game_log(g, "The sigil hums. The Gate yields. Victory!");
                g->plot = PLOT_VICTORY;
                render_show_cursor();
                input_disable_raw_mode();
                exit(0);
            } else {
                game_log(g, "A sealed Gate. A sigil might open it.");
            }
            return;
        }
    }
    game_log(g, "Nothing to interact with.");
}

static void handle_gameplay_input(game_t *g, key_event_t k) {
    entity_t *p = &g->ents[g->player_index];
    int nx = p->x, ny = p->y;
    if (k.code == KEY_CHAR) {
        switch (k.ch) {
        case 'h': nx--; break;
        case 'l': case 'd': nx++; break;
        case 'k': case 'w': ny--; break;
        case 'j': case 's': ny++; break;
        case 'g': pick_up(g); return;
        case 'o':
            /* open door in facing dirs */
            try_open_door(g, p->x + 1, p->y);
            try_open_door(g, p->x - 1, p->y);
            try_open_door(g, p->x, p->y + 1);
            try_open_door(g, p->x, p->y - 1);
            return;
        case 'i': g->mode = MODE_INVENTORY; return;
        case 'p': g->mode = MODE_SKILLS; return;
        case 't': talk(g); return;
        case 'x': interact(g); return;
        case '.': return; /* wait */
        case 'q':
            render_show_cursor();
            input_disable_raw_mode();
            exit(0);
        case 'A': break;
        default: break;
        }
    } else if (k.code == KEY_LEFT) nx--;
    else if (k.code == KEY_RIGHT) nx++;
    else if (k.code == KEY_UP) ny--;
    else if (k.code == KEY_DOWN) ny++;

    if (nx != p->x || ny != p->y) {
        /* if enemy there, attack */
        int idx = entity_at(g, nx, ny);
        if (idx >= 0 && g->ents[idx].type == ENT_ENEMY) {
            int min_d = 1 + ( (g->skills_unlocked_mask & (1u << SKILL_SWIFT)) ? 1 : 0 );
            int dmg = rand_int(min_d, p->atk);
            g->ents[idx].hp -= dmg;
            game_log(g, "You hit %s for %d.", g->ents[idx].name, dmg);
            if (g->ents[idx].hp <= 0) { g->ents[idx].alive = 0; game_log(g, "%s dies.", g->ents[idx].name);
                g->xp += 10; g->gold += rand_int(1, 5);
                if (g->skills_unlocked_mask & (1u << SKILL_SURVIVOR)) { p->hp += 2; if (p->hp > p->hp_max) p->hp = p->hp_max; }
            }
        } else if (can_walk(g, nx, ny)) {
            /* trap trigger if present */
            if (idx >= 0 && g->ents[idx].type == ENT_TRAP && g->ents[idx].alive) {
                int dmg = rand_int(3, 8);
                p->hp -= dmg; if (p->hp < 0) p->hp = 0;
                game_log(g, "You trigger spikes! -%d HP.", dmg);
                g->ents[idx].alive = 0;
            }
            p->x = nx; p->y = ny;
        }
        enemy_ai(g);
    }
}

static void handle_inventory_input(game_t *g, key_event_t k) {
    if (k.code == KEY_ESC) { g->mode = MODE_GAMEPLAY; return; }
    if (k.code == KEY_CHAR) {
        if (k.ch >= 'a' && k.ch <= 'z') {
            int idx = k.ch - 'a';
            g->inv.selected = idx;
        } else if (k.ch == 'u') {
            use_item(g, g->inv.selected);
        } else if (k.ch == 'D') {
            drop_item(g, g->inv.selected);
        } else if (k.ch == 'j' || k.ch == 's') {
            if (g->inv.selected < g->inv.count - 1) g->inv.selected++;
        } else if (k.ch == 'k' || k.ch == 'w') {
            if (g->inv.selected > 0) g->inv.selected--;
        }
    }
}

static void handle_dialogue_input(game_t *g, key_event_t k) {
    if (k.code == KEY_ESC) { g->mode = MODE_GAMEPLAY; g->active_dialogue = NULL; return; }
    if (!g->active_dialogue) { g->mode = MODE_GAMEPLAY; return; }
    if (k.code == KEY_CHAR && k.ch >= 'a' && k.ch <= 'z') {
        int idx = k.ch - 'a';
        if (idx < g->active_dialogue->choice_count) {
            dialogue_node_t *next = dialogue_choose(g->active_dialogue, idx);
            if (next) g->active_dialogue = next;
            else {
                /* small chance to receive an item at end */
                if (rand_int(0, 99) < 30 && g->inv.count < 26) {
                    item_type_t gift = (rand_int(0, 1) ? ITEM_POTION : ITEM_KEY);
                    g->inv.items[g->inv.count++] = gift;
                    game_log(g, "They hand you a %s.", gift == ITEM_POTION ? "potion" : "key");
                } else {
                    game_log(g, "They nod in silence.");
                }
                g->mode = MODE_GAMEPLAY;
                g->active_dialogue = NULL;
            }
        }
    }
}

static int price_for_item(item_type_t it) {
    switch (it) {
    case ITEM_POTION: return 12;
    case ITEM_BOMB: return 20;
    case ITEM_KEY: return 35;
    case ITEM_SIGIL: return 80;
    default: return 1;
    }
}

static void handle_shop_input(game_t *g, key_event_t k) {
    if (k.code == KEY_ESC) { g->mode = MODE_GAMEPLAY; g->active_vendor_idx = -1; return; }
    if (g->active_vendor_idx < 0) { g->mode = MODE_GAMEPLAY; return; }
    vendor_t *sh = &g->ents[g->active_vendor_idx].shop;
    if (k.code == KEY_CHAR) {
        if (k.ch == 'j' || k.ch == 's') { if (g->shop_sel_vendor < sh->count - 1) g->shop_sel_vendor++; }
        else if (k.ch == 'k' || k.ch == 'w') { if (g->shop_sel_vendor > 0) g->shop_sel_vendor--; }
        else if (k.ch == 'J') { if (g->shop_sel_inv < g->inv.count - 1) g->shop_sel_inv++; }
        else if (k.ch == 'K') { if (g->shop_sel_inv > 0) g->shop_sel_inv--; }
        else if (k.ch == 'b') {
            int idx = g->shop_sel_vendor;
            if (idx >= 0 && idx < sh->count) {
                int price = sh->prices[idx];
                if (g->gold >= price && g->inv.count < 26) {
                    g->gold -= price;
                    g->inv.items[g->inv.count++] = sh->items[idx];
                    for (int i = idx; i < sh->count - 1; i++) { sh->items[i] = sh->items[i + 1]; sh->prices[i] = sh->prices[i + 1]; }
                    sh->count--;
                    if (g->shop_sel_vendor >= sh->count) g->shop_sel_vendor = sh->count - 1;
                    game_log(g, "Purchased item.");
                } else {
                    game_log(g, "Cannot buy (gold or space).");
                }
            }
        } else if (k.ch == 'S') {
            int idx = g->shop_sel_inv;
            if (idx >= 0 && idx < g->inv.count) {
                item_type_t it = g->inv.items[idx];
                int val = price_for_item(it) / 2;
                g->gold += val;
                for (int i = idx; i < g->inv.count - 1; i++) g->inv.items[i] = g->inv.items[i + 1];
                g->inv.count--;
                if (g->shop_sel_inv >= g->inv.count) g->shop_sel_inv = g->inv.count - 1;
                game_log(g, "Sold item for %d.", val);
            }
        }
    }
}

static void handle_skills_input(game_t *g, key_event_t k) {
    if (k.code == KEY_ESC) { g->mode = MODE_GAMEPLAY; return; }
    if (k.code == KEY_CHAR && k.ch >= 'a' && k.ch <= 'z') {
        int idx = k.ch - 'a';
        int cnt = 0; skills_defs(&cnt);
        if (idx < cnt) {
            if (skills_unlock(g, (skill_id_t)idx)) {
                game_log(g, "Unlocked %d.", idx);
            } else {
                game_log(g, "Cannot unlock.");
            }
        }
    }
}

void game_loop(game_t *g) {
    render_hide_cursor();
    while (1) {
        render_game(g);
        if (g->mode == MODE_INVENTORY) render_inventory(g);
        else if (g->mode == MODE_DIALOGUE) render_dialogue(g);
        else if (g->mode == MODE_SKILLS) render_skills(g);
        else if (g->mode == MODE_SHOP) render_shop(g);

        key_event_t k = input_read_key();
        if (k.code == KEY_NONE) continue;
        if (g->mode == MODE_GAMEPLAY) {
            if (k.code == KEY_CHAR && k.ch == 'f') {
                attack_adjacent(g);
                enemy_ai(g);
            } else {
                handle_gameplay_input(g, k);
            }
        } else if (g->mode == MODE_INVENTORY) {
            handle_inventory_input(g, k);
        } else if (g->mode == MODE_DIALOGUE) {
            handle_dialogue_input(g, k);
        } else if (g->mode == MODE_SKILLS) {
            handle_skills_input(g, k);
        } else if (g->mode == MODE_SHOP) {
            handle_shop_input(g, k);
        }

        /* Leveling check after each action */
        while (g->xp_to_next > 0 && g->xp >= g->xp_to_next) {
            g->xp -= g->xp_to_next;
            g->level++;
            g->xp_to_next = 30 + (g->level - 1) * 20;
            g->skill_points++;
            entity_t *p = &g->ents[g->player_index];
            p->hp_max += 3; p->atk += 1; p->hp = p->hp_max;
            game_log(g, "Level up! You are now %d.", g->level);
        }
    }
}

void game_shutdown(game_t *g) {
    for (int i = 0; i < g->ent_count; i++) {
        if (g->ents[i].type == ENT_NPC) {
            dialogue_free(g->ents[i].dialogue);
        }
    }
}

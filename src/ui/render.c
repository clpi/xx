#include "render.h"
#include "core/dialogue.h"
#include "core/skills.h"
#include <stdio.h>
#include <math.h>

static void set_color(int idx) {
    if (idx < 0) {
        printf("\x1b[0m");
    } else {
        printf("\x1b[38;5;%dm", idx);
    }
}

static void set_bg(int idx) {
    if (idx < 0) {
        printf("\x1b[0m");
    } else {
        printf("\x1b[48;5;%dm", idx);
    }
}

void render_clear(void) {
    printf("\x1b[2J\x1b[H");
}

void render_hide_cursor(void) { printf("\x1b[?25l"); }
void render_show_cursor(void) { printf("\x1b[?25h\x1b[0m\n"); }

static int map_x0(void) { return 2; }
static int map_y0(void) { return 2; }

static void draw_box(int x0, int y0, int w, int h, const char *title) {
    const char *tl = "┌", *tr = "┐", *bl = "└", *br = "┘", *hz = "─", *vt = "│";
    set_color(250);
    for (int x = 0; x < w; x++) {
        printf("\x1b[%d;%dH%s", y0, x0 + x, x == 0 ? tl : (x == w - 1 ? tr : hz));
        printf("\x1b[%d;%dH%s", y0 + h - 1, x0 + x, x == 0 ? bl : (x == w - 1 ? br : hz));
    }
    for (int y = 1; y < h - 1; y++) {
        printf("\x1b[%d;%dH%s", y0 + y, x0, vt);
        printf("\x1b[%d;%dH%s", y0 + y, x0 + w - 1, vt);
    }
    if (title && *title) {
        printf("\x1b[%d;%dH ", y0, x0 + 2);
        set_color(111);
        printf("%s", title);
        set_color(250);
        printf(" ");
    }
    set_color(-1);
}

static int is_visible(const game_t *g, int x, int y) {
    const entity_t *p = &g->ents[g->player_index];
    int dx = x - p->x, dy = y - p->y;
    int r2 = dx*dx + dy*dy;
    return r2 <= 100; /* radius ~10 */
}

static void draw_map(const game_t *g) {
    int ox = map_x0();
    int oy = map_y0();
    draw_box(ox - 1, oy - 1, MAP_W + 2, MAP_H + 2, "Ember Tunnels");
    const entity_t *p = &g->ents[g->player_index];
    for (int y = 0; y < MAP_H; y++) {
        for (int x = 0; x < MAP_W; x++) {
            int vx = ox + x, vy = oy + y;
            int vis = is_visible(g, x, y);
            if (vis) ((game_t*)g)->seen[y][x] = 1; /* mark explored */
            const char *gs = " ";
            int col = 237;
            switch (g->map[y][x].type) {
            case TILE_WALL: gs = "▓"; col = vis ? 246 : 239; break;
            case TILE_FLOOR: gs = ( (x + y) & 1 ) ? "·" : "'"; col = vis ? 241 : 237; break;
            case TILE_DOOR_CLOSED: gs = "+"; col = vis ? 178 : 94; break;
            case TILE_DOOR_OPEN: gs = "/"; col = vis ? 178 : 94; break;
            case TILE_DOOR_LOCKED: gs = "+"; col = vis ? 160 : 88; break;
            }
            int dx = x - p->x, dy = y - p->y; int d2 = dx*dx + dy*dy;
            if (vis) {
                int shade = (d2 < 9) ? 0 : (d2 < 36 ? -1 : -2);
                int tmp = col + shade; col = tmp < 16 ? col : tmp;
            } else if (((game_t*)g)->seen[y][x]) {
                /* dim memory */
                col = 236;
            } else {
                col = 235; gs = " ";
            }
            printf("\x1b[%d;%dH", vy, vx);
            set_color(col);
            printf("%s", gs);
        }
    }
}

static void draw_entities(const game_t *g) {
    int ox = map_x0();
    int oy = map_y0();
    for (int i = 0; i < g->ent_count; i++) {
        const entity_t *e = &g->ents[i];
        if (!e->alive) continue;
        if (e->type == ENT_TRAP) continue; /* hidden until triggered */
        if (!is_visible(g, e->x, e->y)) continue;
        printf("\x1b[%d;%dH", oy + e->y, ox + e->x);
        set_color(e->color);
        putchar(e->glyph);
        set_color(-1);
    }
    printf("\x1b[%d;1H", MAP_H + oy);
}

static void draw_hp_bar(const entity_t *p, int x0, int y0, int w) {
    double ratio = (p->hp_max > 0) ? (double)p->hp / (double)p->hp_max : 0.0;
    if (ratio < 0) ratio = 0;
    if (ratio > 1) ratio = 1;
    int filled = (int)(ratio * w + 0.5);
    set_color(250); printf("\x1b[%d;%dHHP ", y0, x0);
    for (int i = 0; i < w; i++) {
        if (i < filled) { set_bg(28); set_color(0); }
        else { set_bg(237); set_color(243); }
        putchar(' ');
    }
    set_color(-1);
}

static void draw_sidebar(const game_t *g) {
    int ox = map_x0();
    int oy = map_y0();
    int x0 = ox + MAP_W + 2;
    int y0 = oy - 1;
    int w = 28, h = MAP_H + 2;
    draw_box(x0, y0, w, h, "RogueLite");
    const entity_t *p = &g->ents[g->player_index];
    draw_hp_bar(p, x0 + 2, y0 + 2, w - 6);
    printf("\x1b[%d;%dHATK %d  Lvl %d", y0 + 4, x0 + 2, p->atk, g->level);
    /* XP bar */
    set_color(250); printf("\x1b[%d;%dHXP ", y0 + 5, x0 + 2);
    int wxp = w - 6; int filled = 0;
    if (g->xp_to_next > 0) filled = (int)((double)g->xp / (double)g->xp_to_next * wxp + 0.5);
    for (int i = 0; i < wxp; i++) { set_bg(i < filled ? 99 : 237); set_color(i < filled ? 17 : 243); putchar(' '); }
    set_color(-1);
    printf("\x1b[%d;%dHGold %d  SP %d", y0 + 6, x0 + 2, g->gold, g->skill_points);
    printf("\x1b[%d;%dHInv %d items (i)", y0 + 7, x0 + 2, g->inv.count);
    set_color(111);
    printf("\x1b[%d;%dHControls", y0 + 9, x0 + 2);
    set_color(247);
    printf("\x1b[%d;%dHWASD/Arrows move, f attack", y0 + 10, x0 + 2);
    printf("\x1b[%d;%dHg pick, o open, x interact", y0 + 11, x0 + 2);
    printf("\x1b[%d;%dHt talk, i inv, p skills", y0 + 12, x0 + 2);
    printf("\x1b[%d;%dH. wait, q quit", y0 + 13, x0 + 2);
    set_color(111);
    printf("\x1b[%d;%dHQuest", y0 + 15, x0 + 2);
    set_color(247);
    const char *q = "Explore.";
    switch (g->plot) {
    case PLOT_INTRO: q = "Speak to the Oracle."; break;
    case PLOT_FIND_SIGIL: q = "Find the Ember Sigil."; break;
    case PLOT_OPEN_GATE: q = "Reach the Gate (>)"; break;
    case PLOT_VICTORY: q = "Victory!"; break;
    default: break;
    }
    printf("\x1b[%d;%dH%-*.*s", y0 + 16, x0 + 2, w - 4, w - 4, q);
    set_color(-1);
}

void render_message_bar(const game_t *g) {
    int oy = map_y0();
    int y = oy + MAP_H + 1;
    int w = MAP_W + 2 + 30;
    draw_box(1, y, w, LOG_LINES + 2, "Messages");
    for (int i = 0; i < LOG_LINES; i++) {
        printf("\x1b[%d;%dH", y + 1 + i, 3);
        set_color(109);
        printf("%-*.*s", w - 4, w - 4, g->log[i]);
        set_color(-1);
    }
}

void render_game(const game_t *g) {
    render_clear();
    draw_map(g);
    draw_entities(g);
    draw_sidebar(g);
    render_message_bar(g);
    fflush(stdout);
}

void render_inventory(const game_t *g) {
    int w = 50, h = 18;
    int x0 = map_x0() + 4, y0 = map_y0() + 2;
    draw_box(x0, y0, w, h, "Inventory (u: use, D: drop, ESC: close)");
    for (int i = 0; i < 26 && i < h - 4; i++) {
        int yy = y0 + 2 + i;
        printf("\x1b[%d;%dH", yy, x0 + 2);
        if (i < g->inv.count) {
            const char *name = "Unknown";
            switch (g->inv.items[i]) {
            case ITEM_POTION: name = "Potion (heal 10)"; break;
            case ITEM_BOMB: name = "Bomb (AOE 8)"; break;
            case ITEM_KEY: name = "Key"; break;
            default: break;
            }
            if (i == g->inv.selected) { printf("\x1b[7m"); set_color(51); }
            printf("%c) %s", 'a' + i, name);
            printf("\x1b[0m");
        }
    }
    /* description */
    if (g->inv.count > 0 && g->inv.selected >= 0 && g->inv.selected < g->inv.count) {
        const char *desc = "";
        switch (g->inv.items[g->inv.selected]) {
        case ITEM_POTION: desc = "Restores some health when used."; break;
        case ITEM_BOMB: desc = "Damages nearby foes around you."; break;
        case ITEM_KEY: desc = "Opens locked doors you encounter."; break;
        default: break;
        }
        set_color(109);
        printf("\x1b[%d;%dH%-*.*s", y0 + h - 2, x0 + 2, w - 4, w - 4, desc);
        set_color(-1);
    }
    fflush(stdout);
}

void render_dialogue(const game_t *g) {
    /* centered dialogue box */
    int w = 60, h = 12;
    int x0 = map_x0() + 2, y0 = map_y0() + 3;
    draw_box(x0, y0, w, h, "Conversation (ESC)");
    const dialogue_node_t *d = g->active_dialogue;
    if (!d) return;
    set_color(222);
    printf("\x1b[%d;%dH%s", y0 + 2, x0 + 2, d->prompt);
    set_color(-1);
    for (int i = 0; i < d->choice_count && i < h - 5; i++) {
        printf("\x1b[%d;%dH%c) %s", y0 + 4 + i, x0 + 4, 'a' + i, d->choices[i].text);
    }
    fflush(stdout);
}

void render_skills(const game_t *g) {
    int w = 60, h = 16;
    int x0 = map_x0() + 2, y0 = map_y0() + 2;
    draw_box(x0, y0, w, h, "Skills (u: unlock, ESC)");
    int count = 0; const skill_def_t *defs = skills_defs(&count);
    for (int i = 0; i < count && i < h - 4; i++) {
        const skill_def_t *sd = &defs[i];
        int y = y0 + 2 + i;
        printf("\x1b[%d;%dH%c) ", y, x0 + 2, 'a' + i);
        int unlocked = (g->skills_unlocked_mask & (1u << sd->id));
        if (unlocked) { set_color(40); printf("[UNLOCKED] "); set_color(-1); }
        else if (!g->skill_points || (sd->prereq >= 0 && !(g->skills_unlocked_mask & (1u << sd->prereq)))) {
            set_color(244); printf("[LOCKED] "); set_color(-1);
        } else { set_color(46); printf("[READY] "); set_color(-1); }
        printf("%s - %s", sd->name, sd->desc);
    }
    fflush(stdout);
}

void render_shop(const game_t *g) {
    int w = 64, h = 20;
    int x0 = map_x0() + 1, y0 = map_y0() + 1;
    draw_box(x0, y0, w, h, "Shop (b: buy, S: sell, ESC)");
    printf("\x1b[%d;%dHGold: %d", y0 + 1, x0 + 2, g->gold);
    /* left: vendor */
    draw_box(x0 + 2, y0 + 3, w/2 - 4, h - 6, "Wares");
    if (g->active_vendor_idx >= 0) {
        const vendor_t *sh = &g->ents[g->active_vendor_idx].shop;
        for (int i = 0; i < sh->count && i < h - 8; i++) {
            printf("\x1b[%d;%dH", y0 + 5 + i, x0 + 4);
            if (i == g->shop_sel_vendor) printf("\x1b[7m");
            const char *name = "Unknown";
            switch (sh->items[i]) {
            case ITEM_POTION: name = "Potion"; break;
            case ITEM_BOMB: name = "Bomb"; break;
            case ITEM_KEY: name = "Key"; break;
            case ITEM_SIGIL: name = "Ember Sigil"; break;
            default: break;
            }
            printf("%c) %-16s %3d g", 'a' + i, name, sh->prices[i]);
            printf("\x1b[0m");
        }
    }
    /* right: inventory */
    draw_box(x0 + w/2, y0 + 3, w/2 - 2, h - 6, "Your Pack");
    for (int i = 0; i < g->inv.count && i < h - 8; i++) {
        printf("\x1b[%d;%dH", y0 + 5 + i, x0 + w/2 + 2);
        if (i == g->shop_sel_inv) printf("\x1b[7m");
        const char *name = "Unknown";
        switch (g->inv.items[i]) {
        case ITEM_POTION: name = "Potion"; break;
        case ITEM_BOMB: name = "Bomb"; break;
        case ITEM_KEY: name = "Key"; break;
        case ITEM_SIGIL: name = "Ember Sigil"; break;
        default: break;
        }
        printf("%c) %s", 'a' + i, name);
        printf("\x1b[0m");
    }
    fflush(stdout);
}

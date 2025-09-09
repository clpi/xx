#ifndef UI_RENDER_H
#define UI_RENDER_H

#include "core/game.h"

void render_clear(void);
void render_hide_cursor(void);
void render_show_cursor(void);
void render_game(const game_t *g);
void render_inventory(const game_t *g);
void render_dialogue(const game_t *g);
void render_skills(const game_t *g);
void render_shop(const game_t *g);
void render_message_bar(const game_t *g);

#endif /* UI_RENDER_H */

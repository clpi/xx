#ifndef CORE_SKILLS_H
#define CORE_SKILLS_H

#include "game.h"

typedef enum {
    SKILL_TOUGHNESS = 0,  /* +5 max HP */
    SKILL_POWER,          /* +2 ATK */
    SKILL_BOMBER,         /* +3 bomb dmg */
    SKILL_SURVIVOR,       /* heal 2 on kill */
    SKILL_SWIFT,          /* +1 move ATK min */
    SKILL_SAGE,           /* +1 skill point now */
    SKILL_COUNT
} skill_id_t;

typedef struct {
    skill_id_t id;
    int prereq; /* -1 for none, else skill_id_t */
    const char *name;
    const char *desc;
} skill_def_t;

const skill_def_t *skills_defs(int *out_count);
int skills_is_unlocked(const game_t *g, skill_id_t id);
int skills_can_unlock(const game_t *g, skill_id_t id);
int skills_unlock(game_t *g, skill_id_t id);
void skills_apply_passives(game_t *g);

#endif /* CORE_SKILLS_H */


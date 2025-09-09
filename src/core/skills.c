#include "skills.h"
#include "util.h"
#include <string.h>

static const skill_def_t SKILLS[] = {
    {SKILL_TOUGHNESS, -1, "Toughness", "+5 Max HP."},
    {SKILL_POWER, SKILL_TOUGHNESS, "Power", "+2 Attack."},
    {SKILL_BOMBER, -1, "Bomber", "+3 Bomb damage."},
    {SKILL_SURVIVOR, SKILL_TOUGHNESS, "Survivor", "Heal 2 on kill."},
    {SKILL_SWIFT, -1, "Swift", "+1 min melee dmg."},
    {SKILL_SAGE, -1, "Sage", "+1 skill point now."},
};

const skill_def_t *skills_defs(int *out_count) {
    if (out_count) *out_count = (int)(sizeof(SKILLS) / sizeof(SKILLS[0]));
    return SKILLS;
}

int skills_is_unlocked(const game_t *g, skill_id_t id) {
    return (g->skills_unlocked_mask & (1u << id)) != 0;
}

int skills_can_unlock(const game_t *g, skill_id_t id) {
    if (id < 0 || id >= SKILL_COUNT) return 0;
    if (skills_is_unlocked(g, id)) return 0;
    if (g->skill_points <= 0) return 0;
    int pre = SKILLS[id].prereq;
    if (pre >= 0 && !skills_is_unlocked(g, (skill_id_t)pre)) return 0;
    return 1;
}

static void apply_skill_effect(game_t *g, skill_id_t id) {
    if (id == SKILL_TOUGHNESS) {
        g->ents[g->player_index].hp_max += 5;
        g->ents[g->player_index].hp += 5;
    } else if (id == SKILL_POWER) {
        g->ents[g->player_index].atk += 2;
    } else if (id == SKILL_SAGE) {
        g->skill_points += 1;
    } else if (id == SKILL_SWIFT) {
        /* handled in combat as low-end clamp */
    } else if (id == SKILL_BOMBER) {
        /* handled when using bomb */
    } else if (id == SKILL_SURVIVOR) {
        /* handled on kill */
    }
}

int skills_unlock(game_t *g, skill_id_t id) {
    if (!skills_can_unlock(g, id)) return 0;
    g->skills_unlocked_mask |= (1u << id);
    g->skill_points--;
    apply_skill_effect(g, id);
    return 1;
}

void skills_apply_passives(game_t *g) {
    /* Re-apply additive passives in case of recalculation; currently no-op */
    (void)g;
}


#ifndef CORE_DIALOGUE_H
#define CORE_DIALOGUE_H

#define DIALOGUE_MAX_CHOICES 4

typedef struct dialogue_node dialogue_node_t;

typedef struct {
    char text[96];
    dialogue_node_t *next;
} dialogue_choice_t;

struct dialogue_node {
    char prompt[128];
    dialogue_choice_t choices[DIALOGUE_MAX_CHOICES];
    int choice_count;
};

dialogue_node_t *dialogue_generate(void);
void dialogue_free(dialogue_node_t *root);
dialogue_node_t *dialogue_choose(dialogue_node_t *node, int idx);

#endif /* CORE_DIALOGUE_H */


#include "dialogue.h"
#include "util.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *openers[] = {
    "The tunnels whisper of change.",
    "Stranger, your steps echo fate.",
    "I saw fire beneath the stones.",
    "This place remembers you."
};

static const char *topics[] = {
    "the old gate", "shifting walls", "forgotten names", "the Ember King",
    "rusted keys", "the deep well", "crimson moss", "the sleeping forge"
};

static const char *actions[] = {
    "seek", "avoid", "bargain with", "listen for", "light", "break"
};

static void make_prompt(char *out, size_t n) {
    snprintf(out, n, "%s", openers[rand_int(0, (int)(sizeof(openers)/sizeof(openers[0]))-1)]);
}

static void make_choice(char *out, size_t n) {
    const char *a = actions[rand_int(0, (int)(sizeof(actions)/sizeof(actions[0]))-1)];
    const char *t = topics[rand_int(0, (int)(sizeof(topics)/sizeof(topics[0]))-1)];
    snprintf(out, n, "Ask about %s %s", a, t);
}

dialogue_node_t *dialogue_generate(void) {
    int depth = rand_int(1, 2);
    dialogue_node_t *root = calloc(1, sizeof(dialogue_node_t));
    make_prompt(root->prompt, sizeof(root->prompt));
    root->choice_count = rand_int(2, 3);
    for (int i = 0; i < root->choice_count; i++) {
        make_choice(root->choices[i].text, sizeof(root->choices[i].text));
        if (depth > 0) {
            dialogue_node_t *child = calloc(1, sizeof(dialogue_node_t));
            snprintf(child->prompt, sizeof(child->prompt),
                     "They speak of %s.", topics[rand_int(0, 7)]);
            child->choice_count = rand_int(1, 3);
            for (int j = 0; j < child->choice_count; j++) {
                make_choice(child->choices[j].text, sizeof(child->choices[j].text));
                child->choices[j].next = NULL; /* leaf */
            }
            root->choices[i].next = child;
        }
    }
    return root;
}

void dialogue_free(dialogue_node_t *node) {
    if (!node) return;
    for (int i = 0; i < node->choice_count; i++) {
        dialogue_free(node->choices[i].next);
    }
    free(node);
}

dialogue_node_t *dialogue_choose(dialogue_node_t *node, int idx) {
    if (!node) return NULL;
    if (idx < 0 || idx >= node->choice_count) return NULL;
    return node->choices[idx].next;
}


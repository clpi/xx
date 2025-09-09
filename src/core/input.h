#ifndef CORE_INPUT_H
#define CORE_INPUT_H

#include <stdbool.h>

typedef enum {
    KEY_NONE = 0,
    KEY_ESC = 27,
    KEY_ENTER = 13,
    KEY_SPACE = 32,
    KEY_UP = 1001,
    KEY_DOWN = 1002,
    KEY_LEFT = 1003,
    KEY_RIGHT = 1004,
    KEY_CHAR = 1005
} key_code_t;

typedef struct {
    key_code_t code;
    char ch; /* valid when code == KEY_CHAR */
} key_event_t;

bool input_enable_raw_mode(void);
void input_disable_raw_mode(void);
key_event_t input_read_key(void);
void input_flush(void);

#endif /* CORE_INPUT_H */


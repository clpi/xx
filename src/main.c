#include "core/game.h"
#include "core/input.h"
#include "ui/render.h"
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv) {
    if (argc > 1 && strcmp(argv[1], "--smoke") == 0) {
        game_t game;
        game_init(&game);
        render_game(&game);
        render_show_cursor();
        game_shutdown(&game);
        return 0;
    }

    if (!input_enable_raw_mode()) {
        fprintf(stderr, "Failed to enable raw mode.\n");
        return 1;
    }

    game_t game;
    game_init(&game);
    game_loop(&game);
    game_shutdown(&game);

    input_disable_raw_mode();
    return 0;
}

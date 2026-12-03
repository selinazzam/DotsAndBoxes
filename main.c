#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "game.h"

int main(void)
{
    int mode;

    srand((unsigned int)time(NULL));

    do {
        mode = choose_mode();

        if (mode == 0) {
            break;
        }

        if (!play_game(mode == 2)) {
            break;
        }

    } while (play_again());

    printf("Thanks for playing!\n");

    return 0;
}

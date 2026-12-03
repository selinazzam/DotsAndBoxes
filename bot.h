#ifndef BOT_H
#define BOT_H

#include "board.h"

/* A move = the two dots to connect (same format the human types in). */
typedef struct {
    int r1, c1, r2, c2;
} Move;

/*
 * Picks a move for the bot.
 * Returns 1 and fills *move if a move exists, 0 if the board has no free lines.
 * The move it returns is always valid.
 */
int bot_choose_move(const Board *board, Move *move);

#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include "game.h"
#include "board.h"
#include "bot.h"

static int read_line(char *line, size_t size)
{
    int ch;

    if (!fgets(line, size, stdin))
        return 0;

    if (strchr(line, '\n') || feof(stdin))
        return 1;

    while ((ch = getchar()) != '\n' && ch != EOF) {}

    return -1;
}

static int parse_numbers(char *line, int values[], int capacity)
{
    int n = 0;
    char *end;
    long value;

    while (*line) {
        while (isspace((unsigned char)*line))
            line++;

        if (!*line)
            break;

        if (n == capacity)
            return -1;

        errno = 0;
        value = strtol(line, &end, 10);

        if (end == line ||
            errno == ERANGE ||
            value < INT_MIN ||
            value > INT_MAX ||
            (*end && !isspace((unsigned char)*end)))
            return -1;

        values[n++] = (int)value;
        line = end;
    }

    return n;
}

static void print_scores(const Board *board)
{
    printf("********************************************************\n");
    printf("Player A score: %d\n", getScore(board, 'A'));
    printf("Player B score: %d\n", getScore(board, 'B'));
    printf("********************************************************\n");
}

int choose_mode(void)
{
    char line[256];
    int values[1], got;

    while (1) {
        printf("\n=== Dots and Boxes ===\n");
        printf("1) Two players\n");
        printf("2) Play against the bot (you are Player A)\n");
        printf("Choose 1 or 2 (-1 to quit): ");

        fflush(stdout);

        got = read_line(line, sizeof line);

        if (got == 0)
            return 0;

        if (got == 1 && parse_numbers(line, values, 1) == 1) {
            if (values[0] == -1)
                return 0;

            if (values[0] == 1 || values[0] == 2)
                return values[0];
        }

        printf("Invalid choice.\n");
    }
}

static int read_human_move(Move *move)
{
    char line[256];
    int values[4], n, got;

    fflush(stdout);

    got = read_line(line, sizeof line);

    if (!got)
        return 0;

    n = got == 1 ? parse_numbers(line, values, 4) : -1;

    if (n == 1 && values[0] == -1)
        return 0;

    if (n != 4) {
        printf("Invalid input. Enter four integers.\n");
        return -1;
    }

    *move = (Move){values[0], values[1], values[2], values[3]};

    return 1;
}

int play_game(int vs_bot)
{
    Board board;
    Move move;
    char player = 'A';
    int got, boxes;
    int scoreA, scoreB;

    initializeBoard(&board);
    displayBoard(&board);

    while (!isBoardFull(&board)) {

        if (vs_bot && player == 'B') {

            if (!bot_choose_move(&board, &move)) {
                break;
            }

            printf("Bot (Player B) plays: %d %d %d %d\n",
                   move.r1, move.c1, move.r2, move.c2);

        } else {

            printf("Player %c's turn. Enter the row and column of the first dot (e.g., A0 -> 0 0) and second dot:\n",
                   player);

            got = read_human_move(&move);

            if (got == 0) {
                return 0;
            }

            if (got < 0) {
                continue;
            }
        }

        if (!drawLine(&board, move.r1, move.c1, move.r2, move.c2)) {
            printf("Invalid move. Please try again.\n");
            continue;
        }

        boxes = claimCompletedBoxes(&board, player);

        print_scores(&board);
        displayBoard(&board);

        if (isBoardFull(&board)) {
            break;
        }

        if (boxes > 0) {
            printf("Player %c completed %d box(es) and plays again.\n",
                   player, boxes);
        } else {
            if (player == 'A') {
                player = 'B';
            } else {
                player = 'A';
            }
        }
    }

    scoreA = getScore(&board, 'A');
    scoreB = getScore(&board, 'B');

    printf("\nFinal scores:\n");
    printf("Player A score: %d\n", scoreA);
    printf("Player B score: %d\n", scoreB);

    if (scoreA > scoreB) {
        printf("Player A wins!\n");
    } else if (scoreB > scoreA) {
        printf(vs_bot ? "The bot wins!\n" : "Player B wins!\n");
    } else {
        printf("It's a tie!\n");
    }

    return 1;
}

int play_again(void)
{
    char line[256], *p;
    int got;

    for (;;) {
        printf("\nPlay again? (y/n): ");
        fflush(stdout);

        got = read_line(line, sizeof line);

        if (!got)
            return 0;

        if (got == 1) {
            p = line;

            while (isspace((unsigned char)*p))
                p++;

            if (*p == 'y' || *p == 'Y' ||
                *p == 'n' || *p == 'N') {

                int yes = *p == 'y' || *p == 'Y';

                p++;

                while (isspace((unsigned char)*p))
                    p++;

                if (!*p)
                    return yes;
            }
        }

        printf("Invalid choice.\n");
    }
}

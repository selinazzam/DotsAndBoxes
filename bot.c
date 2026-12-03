#include <stdlib.h>
#include <limits.h>
#include "bot.h"

#define MAX_MOVES ((ROWS + 1) * COLS + ROWS * (COLS + 1))
#define MAX_BOXES (ROWS * COLS)

typedef struct {
    int total_two_sided;
    int chain_count;
    int longest_chain;
} ChainInfo;

static Move make_move(int r1, int c1, int r2, int c2)
{
    Move move = { r1, c1, r2, c2 };
    return move;
}

static int list_free_moves(const Board *board, Move moves[])
{
    int r, c, count = 0;

    for (r = 0; r <= ROWS; r++) {
        for (c = 0; c < COLS; c++) {
            if (!board->horizontal[r][c])
                moves[count++] = make_move(r, c, r, c + 1);
        }
    }

    for (r = 0; r < ROWS; r++) {
        for (c = 0; c <= COLS; c++) {
            if (!board->vertical[r][c])
                moves[count++] = make_move(r, c, r + 1, c);
        }
    }

    return count;
}

static int box_has_sides(const Board *board, int r, int c, int sides)
{
    return r >= 0 && r < ROWS && c >= 0 && c < COLS &&
           board->owner[r][c] == ' ' &&
           countBoxSides(board, r, c) == sides;
}

static int touches_box_with_sides(const Board *board, Move move, int n)
{
    int r, c;

    if (move.r1 == move.r2) {
        r = move.r1;
        c = move.c1 < move.c2 ? move.c1 : move.c2;

        return box_has_sides(board, r - 1, c, n) ||
               box_has_sides(board, r, c, n);
    }

    r = move.r1 < move.r2 ? move.r1 : move.r2;
    c = move.c1;

    return box_has_sides(board, r, c - 1, n) ||
           box_has_sides(board, r, c, n);
}

static int completes_box(const Board *board, Move move)
{
    return touches_box_with_sides(board, move, 3);
}

static int is_safe_move(const Board *board, Move move)
{
    return !touches_box_with_sides(board, move, 2);
}

static int boxes_share_open_edge(const Board *board,
                                 int r1, int c1, int r2, int c2)
{
    if (r1 == r2 && c2 == c1 + 1)
        return !board->vertical[r1][c1 + 1];

    if (r1 == r2 && c1 == c2 + 1)
        return !board->vertical[r1][c1];

    if (c1 == c2 && r2 == r1 + 1)
        return !board->horizontal[r1 + 1][c1];

    if (c1 == c2 && r1 == r2 + 1)
        return !board->horizontal[r1][c1];

    return 0;
}

static ChainInfo analyze_chains(const Board *board)
{
    int visited[ROWS][COLS] = {{0}};
    int queue_r[MAX_BOXES], queue_c[MAX_BOXES];
    ChainInfo info = {0, 0, 0};
    int r, c;

    for (r = 0; r < ROWS; r++) {
        for (c = 0; c < COLS; c++) {
            if (box_has_sides(board, r, c, 2))
                info.total_two_sided++;
        }
    }

    for (r = 0; r < ROWS; r++) {
        for (c = 0; c < COLS; c++) {
            int front = 0, back = 0, component_size = 0;

            if (!box_has_sides(board, r, c, 2) || visited[r][c])
                continue;

            info.chain_count++;
            visited[r][c] = 1;
            queue_r[back] = r;
            queue_c[back++] = c;

            while (front < back) {
                int cr = queue_r[front];
                int cc = queue_c[front];
                int nr, nc;

                front++;
                component_size++;

                for (nr = cr - 1; nr <= cr + 1; nr++) {
                    for (nc = cc - 1; nc <= cc + 1; nc++) {
                        if (abs(nr - cr) + abs(nc - cc) != 1)
                            continue;

                        if (!box_has_sides(board, nr, nc, 2) ||
                            visited[nr][nc] ||
                            !boxes_share_open_edge(board, cr, cc, nr, nc))
                            continue;

                        visited[nr][nc] = 1;
                        queue_r[back] = nr;
                        queue_c[back++] = nc;
                    }
                }
            }

            if (component_size > info.longest_chain)
                info.longest_chain = component_size;
        }
    }

    return info;
}

static int safe_move_score(const Board *board, Move move)
{
    Board copy = *board;
    ChainInfo chains;

    if (!drawLine(&copy, move.r1, move.c1, move.r2, move.c2))
        return INT_MAX;

    chains = analyze_chains(&copy);

    return chains.total_two_sided * 100 +
           chains.longest_chain * 10 +
           chains.chain_count;
}

static int opponent_capture_count(const Board *board, Move first_move)
{
    Board copy = *board;
    Move moves[MAX_MOVES];
    int total = 0;
    int changed = 1;

    if (!drawLine(&copy, first_move.r1, first_move.c1,
                  first_move.r2, first_move.c2))
        return INT_MAX;

    while (changed) {
        int n, i;

        changed = 0;
        n = list_free_moves(&copy, moves);

        for (i = 0; i < n; i++) {
            if (completes_box(&copy, moves[i])) {
                if (drawLine(&copy, moves[i].r1, moves[i].c1,
                             moves[i].r2, moves[i].c2)) {
                    int gained = claimCompletedBoxes(&copy, 'X');

                    total += gained;
                    changed = 1;
                    break;
                }
            }
        }
    }

    return total;
}

static int choose_random_best(const int scores[], int count, int best_score)
{
    int candidates[MAX_MOVES];
    int candidate_count = 0;
    int i;

    for (i = 0; i < count; i++) {
        if (scores[i] == best_score)
            candidates[candidate_count++] = i;
    }

    if (candidate_count == 0)
        return 0;

    return candidates[rand() % candidate_count];
}

#define EXACT_LIMIT 15
#define UNKNOWN INT_MIN

typedef struct {
    unsigned box_masks[MAX_BOXES];
    int box_count, count;
    int memo[1u << EXACT_LIMIT];
} Endgame;

static int exact_gain(const Endgame *end, unsigned remaining, unsigned bit)
{
    int i, gain = 0;

    for (i = 0; i < end->box_count; i++)
        if ((end->box_masks[i] & remaining) == bit)
            gain++;

    return gain;
}

static int exact_value(Endgame *end, unsigned remaining)
{
    int i, best = -MAX_BOXES - 1;

    if (!remaining)
        return 0;

    if (end->memo[remaining] != UNKNOWN)
        return end->memo[remaining];

    for (i = 0; i < end->count; i++) {
        unsigned bit = 1u << i;
        int gain, value;

        if (!(remaining & bit))
            continue;

        gain = exact_gain(end, remaining, bit);
        value = exact_value(end, remaining ^ bit);

        value = gain ? gain + value : -value;

        if (value > best)
            best = value;
    }

    return end->memo[remaining] = best;
}

static int exact_move(const Board *board, const Move moves[], int n)
{
    Endgame end;
    unsigned remaining = (1u << n) - 1u;
    int r, c, i, best = -MAX_BOXES - 1, index = 0;

    end.count = n;
    end.box_count = 0;

    for (i = 0; i <= (int)remaining; i++)
        end.memo[i] = UNKNOWN;

    for (r = 0; r < ROWS; r++) {
        for (c = 0; c < COLS; c++) {
            unsigned mask = 0;

            if (board->owner[r][c] != ' ')
                continue;

            for (i = 0; i < n; i++) {
                Move m = moves[i];

                if ((m.r1 == m.r2 &&
                     m.c1 == c &&
                     (m.r1 == r || m.r1 == r + 1)) ||
                    (m.c1 == m.c2 &&
                     m.r1 == r &&
                     (m.c1 == c || m.c1 == c + 1)))
                    mask |= 1u << i;
            }

            if (mask)
                end.box_masks[end.box_count++] = mask;
        }
    }

    for (i = 0; i < n; i++) {
        unsigned bit = 1u << i;
        int gain = exact_gain(&end, remaining, bit);
        int value = exact_value(&end, remaining ^ bit);

        value = gain ? gain + value : -value;

        if (value > best) {
            best = value;
            index = i;
        }
    }

    return index;
}

int bot_choose_move(const Board *board, Move *move)
{
    Move moves[MAX_MOVES];
    int scores[MAX_MOVES];
    int n, i, safe_count = 0;
    int best_score = INT_MAX;
    int best_index;

    if (board == NULL || move == NULL)
        return 0;

    n = list_free_moves(board, moves);

    if (n == 0)
        return 0;

    if (n <= EXACT_LIMIT) {
        *move = moves[exact_move(board, moves, n)];
        return 1;
    }


    for (i = 0; i < n; i++) {
        if (completes_box(board, moves[i])) {
            *move = moves[i];
            return 1;
        }
    }

    for (i = 0; i < n; i++) {
        if (is_safe_move(board, moves[i])) {
            scores[i] = safe_move_score(board, moves[i]);
            safe_count++;

            if (scores[i] < best_score)
                best_score = scores[i];
        } else {
            scores[i] = INT_MAX;
        }
    }

    if (safe_count > 0) {
        best_index = choose_random_best(scores, n, best_score);
        *move = moves[best_index];
        return 1;
    }
    for (i = 0; i < n; i++) {
        scores[i] = opponent_capture_count(board, moves[i]);

        if (scores[i] < best_score)
            best_score = scores[i];
    }

    best_index = choose_random_best(scores, n, best_score);
    *move = moves[best_index];

    return 1;
}

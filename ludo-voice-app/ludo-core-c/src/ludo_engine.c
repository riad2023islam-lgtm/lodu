#include "ludo_engine.h"

int ludo_init(LudoGame *g, int mask) {
    if (mask < 0 || mask > 15 || !(mask & (mask - 1))) return -1; /* need 2+ players */
    for (int p = 0; p < LUDO_PLAYERS; p++)
        for (int t = 0; t < LUDO_TOKENS; t++) g->pos[p][t] = LUDO_BASE;
    g->active = mask;
    g->turn = 0;
    while (!(mask & (1 << g->turn))) g->turn++;
    g->dice = g->sixes = 0;
    g->winner = -1;
    return 0;
}

int ludo_global_square(int player, int progress) {
    if (progress < 0 || progress > LUDO_LAST_TRACK) return -1;
    return (player * 13 + progress) % 52;
}

int ludo_is_safe(int sq) {
    return sq >= 0 && (sq % 13 == 0 || sq % 13 == 8); /* starts + stars */
}

int ludo_movable(const LudoGame *g, int dice) {
    int mask = 0;
    for (int t = 0; t < LUDO_TOKENS; t++) {
        int p = g->pos[g->turn][t];
        if (p == LUDO_BASE ? dice == 6 : p + dice <= LUDO_FINISH) mask |= 1 << t;
    }
    return mask;
}

static void next_turn(LudoGame *g) {
    do g->turn = (g->turn + 1) % LUDO_PLAYERS;
    while (!(g->active & (1 << g->turn)));
    g->sixes = 0;
}

int ludo_roll(LudoGame *g, int dice) {
    if (g->winner >= 0 || g->dice || dice < 1 || dice > 6) return -1;
    g->sixes = dice == 6 ? g->sixes + 1 : 0;
    int mask = g->sixes == 3 ? 0 : ludo_movable(g, dice);
    if (mask) g->dice = dice;
    else next_turn(g);
    return mask;
}

int ludo_move(LudoGame *g, int token) {
    if (g->winner >= 0 || !g->dice || token < 0 || token >= LUDO_TOKENS) return -1;
    if (!(ludo_movable(g, g->dice) & (1 << token))) return -1;

    int me = g->turn, res = LUDO_MOVED;
    int *p = &g->pos[me][token];
    *p = *p == LUDO_BASE ? 0 : *p + g->dice;

    int sq = ludo_global_square(me, *p);
    if (sq >= 0 && !ludo_is_safe(sq))
        for (int o = 0; o < LUDO_PLAYERS; o++)
            for (int t = 0; o != me && t < LUDO_TOKENS; t++)
                if (ludo_global_square(o, g->pos[o][t]) == sq) {
                    g->pos[o][t] = LUDO_BASE;
                    res |= LUDO_CUT;
                }

    if (*p == LUDO_FINISH) {
        res |= LUDO_HOME;
        int done = 1;
        for (int t = 0; t < LUDO_TOKENS; t++) done &= g->pos[me][t] == LUDO_FINISH;
        if (done) {
            g->winner = me;
            g->dice = 0;
            return res | LUDO_WIN;
        }
    }

    if (g->dice == 6 || (res & (LUDO_CUT | LUDO_HOME))) res |= LUDO_EXTRA;
    else next_turn(g);
    g->dice = 0;
    return res;
}

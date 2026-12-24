#ifndef LUDO_ENGINE_H
#define LUDO_ENGINE_H

#define LUDO_PLAYERS 4
#define LUDO_TOKENS 4
#define LUDO_BASE (-1)      /* token still in yard */
#define LUDO_LAST_TRACK 50  /* 51..55 = home column */
#define LUDO_FINISH 56

/* result flags of ludo_move */
#define LUDO_MOVED 1
#define LUDO_CUT 2
#define LUDO_HOME 4
#define LUDO_EXTRA 8
#define LUDO_WIN 16

typedef struct {
    int pos[LUDO_PLAYERS][LUDO_TOKENS]; /* progress relative to own start */
    int active;  /* bitmask of seats */
    int turn;
    int dice;    /* 0 = waiting for roll */
    int sixes;   /* consecutive sixes */
    int winner;  /* -1 = none */
} LudoGame;

int ludo_init(LudoGame *g, int active_mask);       /* 0 ok, -1 bad mask */
int ludo_movable(const LudoGame *g, int dice);     /* token bitmask */
int ludo_roll(LudoGame *g, int dice);              /* mask, 0 = turn passed, -1 invalid */
int ludo_move(LudoGame *g, int token);             /* flags, -1 invalid */
int ludo_global_square(int player, int progress);  /* 0..51, -1 if off track */
int ludo_is_safe(int square);

#endif

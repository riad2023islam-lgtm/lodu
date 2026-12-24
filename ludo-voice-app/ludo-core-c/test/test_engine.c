#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "ludo_engine.h"

int main(void) {
    LudoGame g;
    assert(ludo_init(&g, 1) == -1);
    assert(ludo_init(&g, 5) == 0);
    assert(ludo_roll(&g, 3) == 0 && g.turn == 2);      /* no move, pass */
    assert(ludo_roll(&g, 6) == 15);
    assert(ludo_move(&g, 0) & LUDO_EXTRA);

    ludo_init(&g, 5);                                  /* cut */
    g.pos[0][0] = 1;  g.pos[2][0] = 29;                /* global 3 */
    ludo_roll(&g, 2);
    assert(ludo_move(&g, 0) & LUDO_CUT);
    assert(g.pos[2][0] == LUDO_BASE && g.turn == 0);

    ludo_init(&g, 5);                                  /* safe square */
    g.pos[0][0] = 6;  g.pos[2][0] = 34;                /* global 8 */
    ludo_roll(&g, 2);
    assert(!(ludo_move(&g, 0) & LUDO_CUT));

    ludo_init(&g, 5);                                  /* three sixes */
    for (int i = 0; i < 2; i++) { ludo_roll(&g, 6); ludo_move(&g, 0); }
    assert(ludo_roll(&g, 6) == 0 && g.turn == 2);

    ludo_init(&g, 5);                                  /* exact roll + win */
    for (int t = 0; t < 3; t++) g.pos[0][t] = LUDO_FINISH;
    g.pos[0][3] = 54;
    assert(ludo_movable(&g, 3) == 0);
    ludo_roll(&g, 2);
    assert(ludo_move(&g, 3) & LUDO_WIN);
    assert(g.winner == 0 && ludo_roll(&g, 1) == -1);

    srand(1);                                          /* random full games */
    for (int n = 0; n < 1000; n++) {
        ludo_init(&g, 15);
        int steps = 0;
        while (g.winner < 0) {
            int m = ludo_roll(&g, rand() % 6 + 1);
            assert(m >= 0 && ++steps < 100000);
            if (m) {
                int t = rand() % 4;
                while (!(m & (1 << t))) t = (t + 1) % 4;
                assert(ludo_move(&g, t) > 0);
            }
        }
    }
    puts("All tests passed");
    return 0;
}

#include <node_api.h>
#include <stdlib.h>
#include "ludo_engine.h"

static void destroy(napi_env e, void *d, void *h) { (void)e; (void)h; free(d); }

static napi_value num(napi_env e, int v) {
    napi_value r; napi_create_int32(e, v, &r); return r;
}

/* reads (handle, int) */
static LudoGame *args(napi_env e, napi_callback_info i, int *n) {
    size_t c = 2; napi_value a[2]; void *g = NULL;
    napi_get_cb_info(e, i, &c, a, NULL, NULL);
    if (c < 1 || napi_get_value_external(e, a[0], &g) != napi_ok) return NULL;
    if (n && (c < 2 || napi_get_value_int32(e, a[1], n) != napi_ok)) *n = -1;
    return g;
}

static napi_value Create(napi_env e, napi_callback_info i) {
    size_t c = 1; napi_value a[1], r; int mask = 0;
    napi_get_cb_info(e, i, &c, a, NULL, NULL);
    if (c) napi_get_value_int32(e, a[0], &mask);
    LudoGame *g = malloc(sizeof *g);
    if (!g || ludo_init(g, mask)) { free(g); napi_throw_error(e, NULL, "bad game"); return NULL; }
    napi_create_external(e, g, destroy, NULL, &r);
    return r;
}

static napi_value Roll(napi_env e, napi_callback_info i) {
    int n; LudoGame *g = args(e, i, &n);
    return num(e, g ? ludo_roll(g, n) : -1);
}

static napi_value Move(napi_env e, napi_callback_info i) {
    int n; LudoGame *g = args(e, i, &n);
    return num(e, g ? ludo_move(g, n) : -1);
}

static napi_value State(napi_env e, napi_callback_info i) {
    LudoGame *g = args(e, i, NULL);
    if (!g) return NULL;
    napi_value o, pos, row;
    napi_create_object(e, &o);
    napi_create_array(e, &pos);
    for (int p = 0; p < LUDO_PLAYERS; p++) {
        napi_create_array(e, &row);
        for (int t = 0; t < LUDO_TOKENS; t++) napi_set_element(e, row, t, num(e, g->pos[p][t]));
        napi_set_element(e, pos, p, row);
    }
    napi_set_named_property(e, o, "pos", pos);
    napi_set_named_property(e, o, "turn", num(e, g->turn));
    napi_set_named_property(e, o, "dice", num(e, g->dice));
    napi_set_named_property(e, o, "winner", num(e, g->winner));
    return o;
}

NAPI_MODULE_INIT() {
    napi_property_descriptor d[] = {
        {"create", 0, Create, 0, 0, 0, napi_enumerable, 0},
        {"roll", 0, Roll, 0, 0, 0, napi_enumerable, 0},
        {"move", 0, Move, 0, 0, 0, napi_enumerable, 0},
        {"state", 0, State, 0, 0, 0, napi_enumerable, 0},
    };
    napi_define_properties(env, exports, 4, d);
    return exports;
}

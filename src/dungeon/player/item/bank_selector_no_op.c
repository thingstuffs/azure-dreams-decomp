#include "dungeon/level.h"

/* Hook called before a banked callback is dispatched. It ignores the incoming selector and returns at once. */
void noop_bank_selector(s32 selector) {
}

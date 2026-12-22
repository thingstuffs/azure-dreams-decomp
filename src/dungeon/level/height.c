#include "dungeon/level.h"

/* Hook called before a banked callback is dispatched. It ignores the incoming selector and returns at once. */
void bank_selector_no_op(s32 selector)
{
}

#include "common.h"
#include "frontend/card/server_imports.h"

/* Passes each of the four referenced values to the devkit release call. */
void card_dev_fade_four_values(CardDevFadeRefs *refs)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        func_80051FBC(*refs->values[i]);
    }
}

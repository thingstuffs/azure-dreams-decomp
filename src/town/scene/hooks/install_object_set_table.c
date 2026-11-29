#include "common.h"
#include "town/scene/script_hooks.h"
#include "m2c_compat.h"
#include "town/scene/hooks.h"

extern M2C_UNK D_800160D0;
extern s32 *installed_object_sets;

/* Stores the address of D_800160D0 in installed_object_sets. */
void install_object_set_table(void) {
    installed_object_sets = &D_800160D0;
}

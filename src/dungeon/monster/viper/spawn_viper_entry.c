#include "common.h"
#include "dungeon/monster/viper.h"


struct ActorRecord *(*const viper_slot_d_spawn_entry[1])(s16, s16, s16, s16) __attribute__((aligned(4))) = {
    spawn_viper_slot_d
};

#ifndef DUNGEON_MONSTER_BELDO_COMMAND_TICKS_DATA_H
#define DUNGEON_MONSTER_BELDO_COMMAND_TICKS_DATA_H

#include "common.h"

struct ObjectNodeHeader;

typedef struct BeldoDirectionCommand {
    u8 repeat_limit;
    u8 command;
} BeldoDirectionCommand;

extern struct ObjectNodeHeader *beldo_active_entity;
extern u16 beldo_command_ticks;
extern BeldoDirectionCommand *beldo_effect_stream;
extern BeldoDirectionCommand *beldo_effect_scripts[3];

#endif

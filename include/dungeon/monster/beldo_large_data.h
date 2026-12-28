#ifndef DUNGEON_MONSTER_BELDO_LARGE_DATA_H
#define DUNGEON_MONSTER_BELDO_LARGE_DATA_H
#include "shared/sprite_part_command.h"

#include "common.h"
#include "dungeon/monster/direction_offset.h"
#include "shared/object_node.h"

extern u8 encounter_recovery_flag;

/* The encounter callbacks read and write the first halfword at 0x801760D8. */
extern s16 encounter_blink_update_flag;

/* One step of an encounter action script (run_beldo_large_action_script). A zero command ends the script; for the
 * jump command 0xD0 the first byte is the signed number of steps to move the cursor. */
typedef struct EncounterScriptStep {
    s8 ticks; /* the step runs for ticks + 1 updates */
    u8 command; /* command in bits 3-7, heading in bits 0-2 */
} EncounterScriptStep;

/* The running encounter script: the script starters set it and the interpreter advances it. */
extern EncounterScriptStep *encounter_script_cursor;

/* create_multi_form_actor and create_scripted_kewne_actor publish the
 * two allocated node headers separately. Their script controls live in the bodies. */
extern ObjectNodeHeader *beldo_actor_node;
extern ObjectNodeHeader *beldo_script_node;

/* Direction steps copied by the encounter script and its particle effect. */
typedef PackedDirectionOffsets Table32;
extern s16 beldo_large_direction_offsets[16];
extern EncounterScriptStep *multi_form_action_scripts[];
extern SpritePartCommand beldo_action_offset_sprite_source[];
extern u8 beldo_initial_direction_frames[];
extern u16 beldo_large_pixels[];

#endif

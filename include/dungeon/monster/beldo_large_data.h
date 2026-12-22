#ifndef DUNGEON_MONSTER_BELDO_LARGE_DATA_H
#define DUNGEON_MONSTER_BELDO_LARGE_DATA_H
#include "shared/sprite_part_command.h"

#include "common.h"
#include "shared/object_node.h"

extern u8 encounter_recovery_flag;

/* The encounter callbacks read and write the first halfword at 0x801760D8. */
extern s16 encounter_blink_update_flag;

/* One step of an encounter action script (run_beldo_large_action_script). A zero command ends the script; for the
 * jump command 0xD0 the first byte is the signed number of steps to move the cursor. */
typedef struct EncounterScriptStep {
    s8 ticks; /* updates the step lasts */
    u8 command; /* command in bits 3-7, heading in bits 0-2 */
} EncounterScriptStep;

/* The running encounter script: the script starters set it and the interpreter advances it. */
extern EncounterScriptStep *encounter_script_cursor;

/* create_multi_form_actor and create_scripted_encounter_object publish the
 * two allocated node headers separately. Their script controls live in the bodies. */
extern ObjectNodeHeader *beldo_actor_nodes;
extern ObjectNodeHeader *beldo_script_node;

/* The encounter starts the indexed script at +0xAB and sets
 * +0xAF. The transition routine clears that flag and sets its adjacent state bytes. */
typedef struct BeldoScriptControl {
    u8 pad_00[0xAB];
    s8 script_index;
    u8 pad_AC[2];
    u8 action_delay;
    u8 script_active;
    u8 transition_phase;
} BeldoScriptControl;

/* Packed directions copied by the encounter script and its particle effect. */
typedef struct { u32 v; } __attribute__((packed)) UA32;
typedef struct { UA32 word[8]; } __attribute__((packed)) Table32;

extern Table32 beldo_script_velocity_steps;
extern s16 beldo_large_direction_offsets[16];
extern EncounterScriptStep *multi_form_action_scripts[];
extern SpritePartCommand beldo_action_offset_sprite_source[];
extern u8 beldo_initial_direction_frames[];
extern u8 beldo_large_pixels[];

#endif

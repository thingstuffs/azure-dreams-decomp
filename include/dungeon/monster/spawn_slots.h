#ifndef DUNGEON_MONSTER_SPAWN_SLOTS_H
#define DUNGEON_MONSTER_SPAWN_SLOTS_H

#include "common.h"

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

/* Placed update and action entries and the frame tables installed by the slot spawners. */
/* Battnel */

/* Clown */
extern u8 clown_slot_d_direction_frames[];
extern u8 clown_slot_d_alt_direction_frames[];

/* Dreamin */
extern u8 dreamin_slot_b_direction_frames[];
extern u8 dreamin_slot_c_direction_frames[];
extern u8 dreamin_slot_d_direction_frames[];

/* Garuda */
extern u8 garuda_slot_a_direction_frames[];
extern u8 garuda_slot_a_sleep_direction_frames[];
void garuda_slot_f_action_callback(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);
extern u8 garuda_slot_f_direction_frames[];
extern u8 garuda_slot_f_sleep_direction_frames[];

/* Griffon */
extern u8 griffon_slot_c_direction_frames[];
extern u8 griffon_slot_c_sleep_direction_frames[];

/* Ifrit */
void ifrit_slot_a_action_resume_address(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);
void ifrit_slot_d_action_resume_address(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

/* Killer */
void killer_slot_b_action_resume_address(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);
extern u8 killer_slot_b_direction_frames[];
extern u8 killer_slot_b_sleep_direction_frames[];
extern u8 killer_slot_c_direction_frames[];
extern u8 killer_slot_c_sleep_direction_frames[];
void killer_slot_d_action_resume_address(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);
extern u8 killer_slot_d_direction_frames[];
extern u8 killer_slot_d_sleep_direction_frames[];

/* Mandara */
extern u8 mandara_slot_a_direction_frames[];
extern u8 mandara_slot_a_sleep_direction_frames[];

/* Stealth */
extern u8 stealth_slot_a_direction_frames[];
extern u8 stealth_slot_a_sleep_direction_frames[];

/* Viper */

/* Zu */
extern u8 zu_slot_e_direction_frames[];
extern u8 zu_slot_e_sleep_direction_frames[];
extern u8 zu_frame_set_6[];
extern u8 zu_slot_f_sleep_direction_frames[];

#endif

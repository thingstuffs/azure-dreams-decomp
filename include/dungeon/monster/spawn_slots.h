#ifndef DUNGEON_MONSTER_SPAWN_SLOTS_H
#define DUNGEON_MONSTER_SPAWN_SLOTS_H

#include "common.h"

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

/* Placed update and action entries and the frame tables installed by the slot spawners. */
/* Battnel */
void D_80158E5C(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);
void D_8016AE5C(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);
void D_8015EE5C(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

/* Clown */
void D_8015F014(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);
extern u8 clown_slot_d_direction_frames[];
extern u8 clown_slot_d_alt_direction_frames[];

/* Dreamin */
extern u8 dreamin_slot_b_direction_frames[];
void D_80158A3C(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *);
void D_80158E68(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);
extern u8 dreamin_slot_c_direction_frames[];
extern u8 dreamin_slot_d_direction_frames[];

/* Garuda */
extern u8 garuda_slot_a_direction_frames[];
extern u8 garuda_slot_a_sleep_direction_frames[];
void D_8016AA78(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *);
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
void D_8014CB40(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *);
extern u8 mandara_slot_a_direction_frames[];
extern u8 mandara_slot_a_sleep_direction_frames[];

/* Stealth */
void D_8014CF74(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);
extern u8 stealth_slot_a_direction_frames[];
extern u8 stealth_slot_a_sleep_direction_frames[];

/* Viper */
void D_8015EE94(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

/* Zu */
extern u8 zu_slot_e_direction_frames[];
extern u8 zu_slot_e_sleep_direction_frames[];
extern u8 zu_frame_set_6[];
extern u8 zu_slot_f_sleep_direction_frames[];

#endif

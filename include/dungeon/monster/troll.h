#ifndef DUNGEON_MONSTER_TROLL_H
#define DUNGEON_MONSTER_TROLL_H

/* Function contracts owned by src/dungeon/monster/troll/ (decision 74; maintained by tools/headers). */
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "records/Rec_func_800A9E70_arg0.h"
void update_troll_behavior(ActorRecord *actor, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *state);
void troll_slot_c_action_callback(ActorRecord *actor, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *state);
s32 try_begin_troll_attack(ActorRecord *action_state, ObjectPosition *facing, SpriteFrameState *origin, ActorRecord *actor);
void begin_troll_attack(ActorRecord *action_input, ObjectPosition *x_offset_input, SpriteFrameState *position_input, ActorRecord *actor_input);
void choose_troll_move(ActorRecord *move_input, ObjectPosition *action_context, SpriteFrameState *position, ActorRecord *actor);










struct SegmentedLineState;
void draw_segmented_motion_lines(struct SegmentedLineState *state, ObjectPosition *position, SpriteFrameState *sprite, s32 depth_bias);
void advance_timed_directional_action(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity);



void advance_troll_attack_sequence(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void advance_troll_attack_animation(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *anim, ActorRecord *actor);
void advance_timed_action_and_effects(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *animation, ActorRecord *actor);
void spawn_growing_rotating_flash(ActorRecord *unused, ObjectPosition *position, SpriteFrameState *unused_sprite);

void create_actor_action_effect(ActorRecord *source_object, ObjectPosition *source_pos, SpriteFrameState *sprite_template, ActorRecord *actor);
void create_targeted_motion_effect(ActorRecord *body, ObjectPosition *position, SpriteFrameState *unused, ActorRecord *target);

void spawn_random_color_burst_particle(ActorRecord *source, ObjectPosition *position, SpriteFrameState *unused_sprite, ActorRecord *unused_actor);

s32 draw_segmented_motion_line_chain(struct SegmentedLineState *state, ObjectPosition *position, SpriteFrameState *sprite);

extern u8 troll_ranged_form_attack_direction_frames[8];
extern u8 troll_slot_c_ranged_form_attack_direction_frames[8];
extern u8 troll_slot_c_ranged_form_dormant_direction_frames[];
extern u8 troll_slot_c_ranged_form_idle_direction_frames[];
extern u8 troll_slot_c_ranged_form_walk_direction_frames[];
extern u8 troll_slot_d_ranged_form_attack_direction_frames[8];
extern u8 troll_slot_f_ranged_form_attack_direction_frames[8];
extern u8 troll_ranged_form_spell_direction_frames[];

extern u8 D_8015DDC4[];
extern u8 D_8015DDCC[];
extern u8 D_8015DDDC[8];
extern u8 D_8015DDE4[8];
extern u8 D_8015DE24[];
extern u8 D_8015DE2C[];
extern u8 D_8015DE54[];
extern u8 D_8015DE5C[];
extern u8 D_80163DDC[8];
extern u8 D_80163DE4[8];
extern u8 D_8016FDDC[8];
extern u8 D_8016FDE4[8];
extern u8 D_80175DDC[8];
extern u8 D_80175DE4[8];
extern u8 D_80175DF4[];
extern u8 D_80175DFC[];

void advance_troll_stored_path(ActorRecord *movement, ObjectPosition *actor_index, SpriteFrameState *actor, ActorRecord *path_state);

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

/* Linked copy of create_targeted_motion_effect. */
void func_8015921C(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

/* Linked copy of create_actor_action_effect. */
void func_801594FC(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

#endif

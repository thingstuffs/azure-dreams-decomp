#ifndef DUNGEON_MONSTER_CYCLONE_H
#define DUNGEON_MONSTER_CYCLONE_H

#include "common.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"

/* Cyclone's sleep frames and the map from view direction to sprite entry. */
extern u8 cyclone_sleep_direction_frames[];
extern u8 cyclone_view_direction_entries[];

/* Radial motion state stored at node body +0. */
typedef struct RandomizedMotionObjectBody {
    u16 update_count;
    u8 pad_02[0x2];
    s16 radial_angle;
    s16 radius;
    u16 radius_growth;
} RandomizedMotionObjectBody;

enum CycloneGrowthPhase {
    CYCLONE_GROWTH_DELAY = 0,
    CYCLONE_GROWING = 1,
    CYCLONE_FULL_SIZE = 2,
};

/* Direction, delay, and scale phase for the delayed directional render object. */
typedef struct DirectionalRenderObjectBody {
    s16 phase;
    s16 ticks;
    s16 facing_angle;
} DirectionalRenderObjectBody;

struct DirectionalClutEffectBody;

void update_cyclone_lunge_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                 ActorRecord *actor);

void begin_cyclone_appetite_change_missed(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                          ActorRecord *actor);

void update_cyclone_defeat(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

ObjectNodeHeader *create_directional_target_object(ActorRecord *actor, ObjectPosition *position,
                                                   SpriteFrameState *sprite);
ObjectNodeHeader *create_directional_effect(ActorRecord *body, ObjectPosition *initial_motion,
                                            SpriteFrameState *source_sprite);
ObjectNodeHeader *create_offset_directional_effect(ActorRecord *body, ObjectPosition *position,
                                                   SpriteFrameState *source_sprite);
ObjectNodeHeader *create_directional_render_object(ActorRecord *actor, ObjectPosition *origin,
                                                   SpriteFrameState *source_sprite);
ObjectNodeHeader *create_cyclone_travel_effect(ActorRecord *actor, ObjectPosition *start_pos,
                                               SpriteFrameState *source_sprite);
ObjectNodeHeader *create_cyclone_sprite_traveling_to_target(ActorRecord *owner, ObjectPosition *position,
                                                            SpriteFrameState *sprite);
void update_cyclone_appetite_change(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                    ActorRecord *actor);
void wait_cyclone_mp_recovery(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor);

void update_cyclone_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void choose_cyclone_move(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

/* Callback entry points. */
s32 try_inflict_anorexia(ActorRecord *actor);
ObjectNodeHeader *create_randomized_motion_object(ActorRecord *owner, ObjectPosition *origin);

void advance_path_motion(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void update_radial_motion_or_complete(RandomizedMotionObjectBody *motion, ObjectPosition *position,
                                      SpriteFrameState *sprite);

void begin_cyclone_appetite_change_blocked(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                           ActorRecord *actor);
void begin_cyclone_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
s16 try_begin_cyclone_appetite_change_ahead(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                            ActorRecord *actor);
void begin_cyclone_appetite_change(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                   ActorRecord *actor);

s32 clear_anorexia_if_present(ActorRecord *actor);
void show_anorexia_result_message(s32 inflicted, ActorRecord *actor);

/* Body of the directional effect nodes the cyclone creators make: an update step, the facing direction
 * (0-7) and the clut base the handlers offset by direction and step. */
typedef struct DirectionalClutEffectBody {
    u16 step;
    u8 pad02[2];
    s16 direction_index;
    u16 base_clut;
} DirectionalClutEffectBody;

extern u8 cyclone_attack_start_direction_frames[];
extern u8 cyclone_defeat_direction_frames[];
extern u8 dungeon_cyclone_exclamation_message[];
extern u8 cyclone_hurt_direction_frames[];
extern u32 cyclone_palette_row[];

extern u8 cyclone_primary_entity_message[9];
extern u8 cyclone_anorexia_inflicted_suffix_text[];
extern u8 cyclone_anorexia_resisted_lead_text[];
extern u8 cyclone_alternate_entity_message[9];
void update_cyclone_motion_and_facing(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite);
void update_eight_tick_animation(DirectionalClutEffectBody *anim, ObjectPosition *position, SpriteFrameState *sprite);
void update_cyclone_frame_effect(DirectionalClutEffectBody *anim_state, ObjectPosition *position,
                                 SpriteFrameState *sprite);
void grow_object_after_delay(DirectionalRenderObjectBody *animation, ObjectPosition *unused_position,
                             SpriteFrameState *sprite);
extern u8 cyclone_wait_direction_frames[];

void show_entity_message(s32 alternate_message, ActorRecord *entity);
/* 0x801763CC: show_entity_message a second time in the same image; update_cyclone_appetite_change calls both */
void show_entity_message_second_copy(s32, struct ActorRecord *);

/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
enum CycloneState {
    CYCLONE_STATE_CHANGE_APPETITE = 0x17, /* party side: cure anorexia of the target; enemy: inflict it */
    CYCLONE_STATE_APPETITE_BLOCKED = 0x18, /* the same gesture, stopped by a wall before any target */
    CYCLONE_STATE_APPETITE_MISSED = 0x19, /* the same gesture, ended by a floor step or with no target in reach */
};

/* ActorRecord.action_phase of the actions with which Cyclone creates an effect object. */
enum CycloneEffectPhase {
    CYCLONE_EFFECT_CREATE = 0, /* wait for the step to frame 1 or the end of the frames, then create the object; off screen go to FINISH */
    CYCLONE_EFFECT_WAIT = 1, /* wait for the ticks of the object (one tick in update_cyclone_appetite_no_effect, see its BUG note); the anorexia action sets or clears the status at the end */
    CYCLONE_EFFECT_FINISH = 2, /* wait four ticks or until the frames end, spend MP, give control back */
};

#endif

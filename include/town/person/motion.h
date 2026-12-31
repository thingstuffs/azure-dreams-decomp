#ifndef TOWN_PERSON_MOTION_H
#define TOWN_PERSON_MOTION_H
#include "shared/sprite_frame_state.h"
struct TownObjectRecord;
struct SpriteFrameState;
struct TownObjectRecord;
/* Person movement, roaming, reactions and jumps. */

#include "common.h"
#include "shared/town_object.h"
#include "shared/dungeon_delay_views.h"
#include "shared/entity.h"

/* advance_bounded_roaming_motion.c */
void update_bounded_roaming_motion(struct TownObjectRecord *entity, ObjectPosition *position,
                                   struct SpriteFrameState *sprite);

/* update_bouncing_fall.c */
void update_bouncing_fall(TownObjectRecord *entity, ObjectPosition *position, struct SpriteFrameState *sprite);

/* rise_person_until_jump_apex.c */
void rise_person_until_jump_apex(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *sprite);

/* advance_reaction_motion_to_limit.c */
void advance_reaction_motion_to_limit(struct TownObjectRecord *object, struct ObjectPosition *position,
                                      struct SpriteFrameState *sprite);

/* advance_vertical_motion_and_bounce.c */
void advance_vertical_motion_and_bounce(TownObjectRecord *actor, ObjectPosition *position,
                                        struct SpriteFrameState *sprite);

/* start_jump_after_delay.c */
void start_jump_after_delay(struct TownObjectRecord *object, ObjectPosition *motion);

/* get_facing_sector.c */
u32 get_facing_sector(s32 angle);

/* initialize_object_animation_and_facing.c */
void init_object_animation_and_facing(TownObjectRecord *object, struct ObjectPosition *position,
                                      struct SpriteFrameState *sprite);

void move_reaction_toward_target(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *sprite);

/* move_coordinates_halfway_toward_target.c */
void move_coordinates_halfway_toward_target(struct TownObjectRecord *object, ObjectPosition *position);

/* move_mother_event_output_to_target.c */
void move_mother_event_output_to_target(TownObjectRecord *object, ObjectPosition *position,
                                        struct SpriteFrameState *sprite);

/* move_person_z_halfway_to_offset_from_player.c */
void move_person_z_halfway_to_offset_from_player(TownObjectRecord *actor, ObjectPosition *motion);

void approach_person_sample(TownObjectRecord *object, ObjectPosition *coords);

/* move_person_toward_sample.c */
void move_person_toward_sample(TownObjectRecord *object, ObjectPosition *position);

/* update_person_jump_at_speed_10.c */
void update_person_jump_at_speed_10(TownObjectRecord *jump_state, struct ObjectPosition *position,
                                    struct SpriteFrameState *sprite);

/* update_jump_motion.c */
void update_jump_motion(TownObjectRecord *actor, struct ObjectPosition *motion, struct SpriteFrameState *sprite,
                        s16 jump_velocity);

/* update_spin_vertical_motion_and_bounces.c */
void update_spin_vertical_motion_and_bounces(TownObjectRecord *entity, ObjectPosition *position,
                                             struct SpriteFrameState *sprite);

/* update_turning_motion_and_timer.c */
void update_turning_motion_and_timer(struct TownObjectRecord *actor, ObjectPosition *position,
                                     SpriteFrameState *sprite);

extern TownAnimationSource halfway_motion_heading_entries[];
extern s32 bounce_launch_z_velocities[];

/* Linked copy of update_jump_motion. */
void update_jump_motion_b(TownObjectRecord *actor, struct ObjectPosition *motion, struct SpriteFrameState *sprite,
                          s16 jump_velocity);

/* Walks a person on within its roaming range; at the edge it stops and starts a random wait. */
void update_bounded_motion(struct TownObjectRecord *, struct ObjectPosition *, struct SpriteFrameState *);

/* advance_reaction_rise.c */
void update_reaction_rise(struct TownObjectRecord *object, struct ObjectPosition *position,
                          struct SpriteFrameState *sprite);
#endif

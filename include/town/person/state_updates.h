#ifndef TOWN_PERSON_STATE_UPDATES_H
#define TOWN_PERSON_STATE_UPDATES_H

#include "common.h"
#include "shared/town_object.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"

void reload_actor_animation_and_setup_path(TownObjectRecord *object, ObjectPosition *unused_position,
                                           SpriteFrameState *sprite);
void start_random_wait_before_moving(TownObjectRecord *object, ObjectPosition *unused_position,
                                     SpriteFrameState *sprite);
void wait_then_choose_roaming_action(TownObjectRecord *entity, ObjectPosition *position, SpriteFrameState *sprite);
void update_kewne_follower(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

void dispatch_status_triggered_update(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

void dispatch_object_state(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

void schedule_person_reset_after_animation(TownObjectRecord *object, ObjectPosition *unused_position,
                                           SpriteFrameState *unused_sprite);
void schedule_handler_restore_after_animation(TownObjectRecord *object, ObjectPosition *position,
                                              SpriteFrameState *sprite);

void start_nico_leaving_screen(TownObjectRecord *actor, ObjectPosition *unused_position, SpriteFrameState *sprite);

void start_bounded_roaming(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

struct ObjectPosition;
struct SpriteFrameState;
struct TownObjectRecord;

/* Linked copy of start_bounded_roaming. */
void start_person_spinning_bounces(struct TownObjectRecord *, struct ObjectPosition *, struct SpriteFrameState *);

#endif

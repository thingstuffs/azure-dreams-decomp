#ifndef TOWN_EVENT_OBJECT_H
#define TOWN_EVENT_OBJECT_H
struct TownPlayerRecord;
/* Prototypes of the functions defined in src/town/event/object/. */

#include "common.h"
#include "shared/town_object.h"
#include "shared/entity.h"

struct SpriteFrameState;

/* check_object_type_and_data_tag.c */
s32 is_music_box_item(struct DungeonItemEntry *item);

/* dispatch_object_event_or_retire.c */
void dispatch_object_event_or_retire(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *sprite);

/* initialize_moving_object.c */
void initialize_moving_object(TownObjectRecord *state_owner, TownObjectRecord *object);

/* initialize_object_action_with_default_data.c */
void initialize_object_action_with_default_data(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *sprite);

/* initialize_object_and_maybe_play_sound.c */
struct MovingCollider;
struct SpriteFrameState;
void init_carried_object_and_play_music_box(TownObjectRecord *object, struct MovingCollider *collider, ObjectPosition *motion, struct SpriteFrameState *unused_sprite);

/* initialize_timed_object_action.c */
#include "shared/sprite_frame_state.h"
void init_semitransparent_actor_action(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* select_object_value_by_height_band.c */
void set_actor_motion_and_height_sprite(TownObjectRecord *object, void *collider, ObjectPosition *position, struct SpriteFrameState *sprite);

/* Functions and data declared for other files. */

void update_player_slide_until_timer_or_input(struct TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite);

extern s32 timed_object_action_sprite_source[];

#endif

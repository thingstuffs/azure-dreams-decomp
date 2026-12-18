#ifndef TOWN_EVENT_STATE_H
#define TOWN_EVENT_STATE_H
/* Prototypes of the functions defined in src/town/event/state/ (one true prototype each; maintained by tools/headers). */

#include "common.h"
#include "records/Rec_D_800CFCB4.h"
#include "shared/town_object.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/vector.h"

struct MovingCollider;
struct CollisionBounds;
struct ObjectNodeHeader;
struct SpriteFrameState;

/* Callback entry in the preserved town transfer image. */

/* initialize_object_state_from_selector.c */
void initialize_object_state_from_selector(TownObjectRecord *context, ObjectPosition *selector, SpriteFrameState *state);

/* initialize_optional_object_state.c */
void initialize_optional_object_state(TownObjectRecord *object, ObjectPosition *context, SpriteFrameState *sprite, void *init_value);

/* init_trigger_action_object.c */
void init_trigger_action_object(TownObjectRecord *record_data, ObjectPosition *placement, struct SpriteFrameState *unused_sprite);

/* init_item_flag_check_object.c */
void init_item_flag_check_object(TownObjectRecord *record_data, ObjectPosition *placement, struct SpriteFrameState *unused_sprite);

/* select_object_state_by_mode.c */
void select_object_state_by_mode(TownObjectRecord *record, ObjectPosition *context, SpriteFrameState *state, s32 *default_value, s32 *alternate_value, struct CollisionBounds *bounds);

/* set_actor_drop_state.c */
void set_actor_drop_state(TownObjectRecord *object, struct MovingCollider *state, struct ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);

/* spawn_and_flag_object_parts_g01128.c */
void spawn_and_flag_object_parts(struct TownObjectRecord *object, s32 unused, ObjectPosition *position);
void unlink_and_remove_scene_object(TownObjectRecord *object, struct MovingCollider *unused_owner, ObjectPosition *unused_position, s32 unused_dispatch_param);
struct ObjectNodeHeader *create_town_effect_object(struct ObjectNodeHeader *parent, IntVector3 *position, void *update_callback, void *state_callback);
void run_object_secondary_callback(struct TownObjectRecord *object, ObjectPosition *motion, SpriteFrameState *context);
void update_timed_object_to_height_limit(TownObjectRecord *object, ObjectPosition *motion, SpriteFrameState *appearance);
void fade_object_primitive(void *object, ObjectPosition *unusedContext, SpriteFrameState *primitive);
void spawn_randomized_effect_parts(struct TownObjectRecord *source_data, IntVector3 *origin);

extern s32 selector_object_sprite_source[];

#endif

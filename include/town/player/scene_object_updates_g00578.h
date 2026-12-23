#ifndef TOWN_PLAYER_SCENE_OBJECT_UPDATES_G00578_H
#define TOWN_PLAYER_SCENE_OBJECT_UPDATES_G00578_H
/* Initialize and update enabled player scene objects. */

#include "common.h"
#include "town/scene/list_setup.h"
#include "town/event/object_setup.h"
#include "shared/sprite_frame_state.h"
#include "script_symbols.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/entity_objects.h"
#include "town/person/object/initialize_object_entries_api.h"
#include "shared/town_object.h"
#include "shared/dungeon_delay_views.h"
#include "town/person/position.h"
#include "slus.h"


/* The bicycle dispatcher passes the same Town body in its first two slots, followed by the node position and sprite. */

#include "engine/object.h"
extern s32 bike_default_position[];
extern TownStateHandler bicycle_object_state_handlers[];
extern struct CollisionBounds bicycle_collision_bounds;
extern void *bicycle_slow_update_entries[];
extern void *bicycle_slow_start_entries[];
extern void *bicycle_fast_update_entries[];
extern void *bicycle_fast_start_entries[];
#include "town/data.h"
extern void **bicycle_update_entries_read_alias;
#include "town/player/state.h"
#include "town/player/effect_handlers_g00576.h"
#include "town/player.h"

extern s32 bike_saved_position[];
extern SpritePartCommand *bicycle_flagged_entry_lists[];
extern void **bicycle_update_entries;
extern void **bicycle_start_entries[1];

/* Functions defined in this file. */
void initialize_enabled_scene_object(void);
void update_entity_sprite_and_effects(TownObjectRecord *entity, ObjectPosition *position, SpriteFrameState *sprite);
void start_bicycle_at_view_reference(TownObjectRecord *object, TownObjectRecord *state, ObjectPosition *motion, SpriteFrameState *sprite);
void update_bicycle_position_and_heading(TownObjectRecord *object, TownObjectRecord *update_context, ObjectPosition *position, SpriteFrameState *sprite);

#endif

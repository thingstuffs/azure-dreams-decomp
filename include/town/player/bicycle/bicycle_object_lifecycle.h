#ifndef TOWN_PLAYER_BICYCLE_BICYCLE_OBJECT_LIFECYCLE_H
#define TOWN_PLAYER_BICYCLE_BICYCLE_OBJECT_LIFECYCLE_H
/* The player's bicycle: created when owned, follows the rider's position and facing, and its position is saved on
 * dismount. */

#include "common.h"
#include "town/scene/list_setup.h"
#include "town/event/object_setup.h"
#include "shared/sprite_frame_state.h"
#include "script_symbols.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/entity_objects.h"
#include "shared/fixed_vector.h"
#include "town/person/object/set_direction_animations.h"
#include "shared/town_object.h"
#include "shared/dungeon_delay_views.h"
#include "town/person/position.h"
#include "slus.h"

/* The bicycle dispatcher passes the same Town body in its first two slots, followed by the node position and sprite. */

#include "engine/object.h"
extern FixedVector3 bike_default_position;
extern TownStateHandler bicycle_object_state_handlers[];
extern struct CollisionBounds bicycle_collision_bounds;
extern TownAnimationSource bicycle_slow_update_entries[];
extern TownAnimationSource bicycle_slow_start_entries[];
extern TownAnimationSource bicycle_fast_update_entries[];
extern TownAnimationSource bicycle_fast_start_entries[];
#include "town/data.h"
extern TownAnimationSource *bicycle_update_entries_read_alias;
#include "town/player/state.h"
#include "town/player/bicycle/start_player_bicycle_ride.h"
#include "town/player.h"

extern FixedVector3 bike_saved_position;
extern SpritePartCommand *bicycle_flagged_entry_lists[];
extern TownAnimationSource *bicycle_update_entries;
extern TownAnimationSource *bicycle_start_entries[1];

void create_owned_bicycle(void);
void update_entity_sprite_and_effects(TownObjectRecord *entity, ObjectPosition *position, SpriteFrameState *sprite);
void start_bicycle_at_view_reference(TownObjectRecord *object, TownObjectRecord *same_object, ObjectPosition *motion,
                                     SpriteFrameState *sprite);
void update_bicycle_position_and_heading(TownObjectRecord *object, TownObjectRecord *same_object,
                                         ObjectPosition *position, SpriteFrameState *sprite);

#endif

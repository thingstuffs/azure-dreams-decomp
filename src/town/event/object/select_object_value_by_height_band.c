#include "common.h"
#include "shared/position_query.h"
#include "shared/sprite_frame_state.h"
#include "shared/town_object.h"
#include "shared/entity.h"
#include "shared/entity_height_offsets.h"
#include "town/map/position/read_map_cell_at_tile_g01115.h"
#include "town/event/object.h"
#include "town/event/motion.h"
#include "town/map.h"
#include "town/data.h"

/* Sets the motion state, then picks one of three sprites by how far the object is below the tile's height limit
 * (under 0x19, under 0x29, more). */
void set_actor_motion_and_height_sprite(TownObjectRecord *object, struct SceneCollider *collider, ObjectPosition *position, SpriteFrameState *sprite)
{
    s32 table_index;
    s16 z_over_limit;

    set_actor_motion_state(object, collider, position, sprite);
    if (object->animation_tables.bands == 0) {
        return;
    }

    table_index = get_cell_height_limit_group(
        read_map_cell_at_world_position(position->x.w.i, position->y.w.i) & 0xFFFF);
    if (table_index != 0) {
        z_over_limit = position->z.w.i - terrain_height_limits[table_index];
        if (z_over_limit >= 0x19) {
            if (z_over_limit < 0x29) {
                sprite->source =
                    object->animation_tables.bands->sources[1];
                return;
            }
            sprite->source =
                object->animation_tables.bands->sources[2];
            return;
        }
    }

    sprite->source = object->animation_tables.bands->sources[0];
}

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

/* Selects one of three object values using a position-based table difference. */
void select_object_value_by_height_band(TownObjectRecord *object, void *context, ObjectPosition *position, SpriteFrameState *sprite)
{
    s32 table_index;
    s16 table_delta;

    set_actor_motion_state(object, context, position, sprite);
    if (object->animation_tables.bands == 0) {
        return;
    }

    table_index = check_masked_value_in_current_range(
        read_map_cell_at_world_position(position->x.w.i, position->y.w.i) & 0xFFFF);
    if (table_index != 0) {
        table_delta = position->z.w.i - terrain_height_limits[table_index];
        if (table_delta >= 0x19) {
            if (table_delta < 0x29) {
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

#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_delay_views.h"
#include "town/map.h"
#include "town/map/position.h"
#include "town/person.h"

/* Sets the record's pointer and state and copies its signed byte to the output's high half. */
void init_paired_radial_effect_spawner(TownObjectRecord *record_data, ObjectPosition *position, struct SpriteFrameState *unused_sprite) {
    NODE_HEADER(record_data)->update_callback = &spawn_paired_radial_effects;
    position->z.v = (s8)record_data->variant << 0x10;
    record_data->timer = 5;
}

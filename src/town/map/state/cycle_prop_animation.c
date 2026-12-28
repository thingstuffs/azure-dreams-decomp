#include "engine/graphics/sprite_animation.h"
#include "modules/town_map_props.h"
#include "common.h"
#include "shared/town_object.h"
#include "shared/sprite_source.h"
#include "town/map/state.h"
#include "engine/script.h"

/* Advances sprite animation and cycles two animation entries as the script and object checks change. */
void cycle_prop_animation(TownObjectRecord *prop, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    advance_sprite_animation_and_textures(sprite);
    switch (prop->phase) {
    case 0:
        if ((is_runtime_script_or_map_change_pending() != 0) && (check_town_target_and_callback(prop) != 0)) {
            select_record_entry_and_value(sprite, prop->tail.sprite_prop.sources[1], 0);
            prop->phase++;
        }
        break;
    case 1:
        if ((is_runtime_script_or_map_change_pending() == 0) || (check_town_target_and_callback(prop) == 0)) {
            prop->phase++;
        }
        break;
    case 2:
        if ((is_runtime_script_or_map_change_pending() != 0) && (check_town_target_and_callback(prop) != 0)) {
            select_record_entry_and_value(sprite, prop->tail.sprite_prop.sources[0], 0);
            prop->phase++;
        }
        break;
    case 3:
        if ((is_runtime_script_or_map_change_pending() == 0) || (check_town_target_and_callback(prop) == 0)) {
            prop->phase = 0;
        }
        break;
    }
}

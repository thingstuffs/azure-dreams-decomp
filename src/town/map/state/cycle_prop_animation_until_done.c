#include "engine/graphics/sprite_animation.h"
#include "modules/town_map_props.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/town_object.h"
#include "shared/sprite_source.h"
#include "town/map/state.h"
#include "engine/script.h"

/* Cycles a town prop's animations as its script-controlled trigger becomes active or inactive. */
void cycle_prop_animation_until_done(TownObjectRecord *self, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    SpriteSourceEntry *callValue;

    advance_sprite_animation_and_textures(sprite);
    switch (self->phase) {
    case 0:
        if (is_runtime_script_or_map_change_pending() && check_town_target_and_callback(self)) {
            callValue = self->tail.sprite_prop.sources[1];
            select_record_entry_and_value(sprite, callValue, 0);
            self->phase++;
            return;
        }
        return;
    case 1:
        if (sprite->flags & SPRITE_ANIM_DONE) {
            callValue = self->tail.sprite_prop.sources[2];
            select_record_entry_and_value(sprite, callValue, 0);
            self->phase++;
            return;
        }
        return;
    case 2:
        if (is_runtime_script_or_map_change_pending() && check_town_target_and_callback(self)) {
            return;
        }
        self->phase++;
        return;
    case 3:
        if (!(is_runtime_script_or_map_change_pending() && check_town_target_and_callback(self))) {
            return;
        }
        callValue = self->tail.sprite_prop.sources[0];
        select_record_entry_and_value(sprite, callValue, 0);
        self->phase++;
        return;
    case 4:
        if (is_runtime_script_or_map_change_pending()) {
            if (check_town_target_and_callback(self)) {
                return;
            }
        }
        self->phase = 0;
    }
}

#include "engine/graphics/sprite_animation.h"
#include "town/map/yorozu_props.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/town_object.h"
#include "shared/sprite_source.h"
#include "town/map/state.h"
#include "engine/script.h"

/* One use plays activate, then after_activation once the animation finishes. The next use plays reset. */
void cycle_prop_animation_until_done(TownObjectRecord *self, ObjectPosition *unused_position,
                                     SpriteFrameState *sprite) {
    SpriteSourceEntry *source;

    advance_sprite_animation_and_textures(sprite);
    switch (self->phase) {
    case 0:
        if (is_runtime_script_or_map_change_pending() && check_town_target_and_callback(self)) {
            source = self->tail.sprite_prop.activate;
            select_record_entry_and_value(sprite, source, 0);
            self->phase++;
            return;
        }
        return;
    case 1:
        if (sprite->flags & SPRITE_ANIM_DONE) {
            source = self->tail.sprite_prop.after_activation;
            select_record_entry_and_value(sprite, source, 0);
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
        source = self->tail.sprite_prop.reset;
        select_record_entry_and_value(sprite, source, 0);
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

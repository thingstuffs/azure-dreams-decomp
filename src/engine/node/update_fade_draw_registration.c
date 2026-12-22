#include "common.h"

#include "engine/graphics.h"
#include "engine/effect/fade_manager.h"
#include "engine/node.h"
#include "slus.h"
#include "slus/gp_shared_8099c.h"

/* Routes state processing according to the global gate and state flag. */
void update_fade_draw_registration(FadeManagerBody *fade, SpriteFrameState *sprite) {
    if (object_render_cancel_switch == 0) {
        if ((u8)fade->has_source != 0) {
            register_node_if_unregistered(fade, draw_linked_sprites);
            advance_sprite_animation_and_textures(sprite);
            return;
        }
    }

    unlink_node_if_registered(fade);
}

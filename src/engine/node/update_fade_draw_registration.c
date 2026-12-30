#include "common.h"

#include "engine/graphics.h"
#include "engine/effect/fade_manager.h"
#include "engine/node.h"
#include "slus.h"
#include "engine/object/linked_sprite_display.h"

/* When drawing is allowed and the fade has a source, register the fade node for drawing and advance its sprite
 * animation. Otherwise unlink it. */
void update_fade_draw_registration(FadeManagerBody *fade, SpriteFrameState *sprite) {
    if (object_render_cancel_switch == 0) {
        if (fade->has_source != 0) {
            register_node_if_unregistered(fade, draw_linked_sprites);
            advance_sprite_animation_and_textures(sprite);
            return;
        }
    }

    unlink_node_if_registered(fade);
}

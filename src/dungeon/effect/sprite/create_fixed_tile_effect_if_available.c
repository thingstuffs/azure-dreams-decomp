#include "script_symbols.h"
#include "shared/dungeon_height_query.h"
#include "shared/object_node.h"
#include "engine/graphics.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "engine/runtime.h"
#include "engine/node.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/effect/sprite/fixed_tile_resources.h"
#include "engine/scene.h"
#include "script_symbols.h"


 /* overlays/dungeon/first_pass_matched/func_80D403A8.c */

/* Conditionally creates and initializes a type 0x12 object. */
void create_fixed_tile_effect_if_available(void) {
    ObjectPosition *graphics;
    ObjectNodeHeader *object;
    SpriteFrameState *animation;

    if (test_resident_bit(F_end_ending) == 0) {
        file_load_com(&fixed_tile_effect_resource_desc);
        object = allocate_flagged_object_node(NODE_WITH_SPRITE);
        if (object != NULL) {
            object->update_callback = &update_pulsing_actor_color;
            register_node(object, draw_linked_sprites_clipped);
            graphics = object->position;
            graphics->x.w.i = 0x820;
            graphics->y.w.i = 0x820;
            graphics->z.w.i = get_surface_height_at_coordinates(graphics->x.w.i, 0x820);
            animation = object->sprite;
            animation->scale_x = animation->scale_y = ONE;
            animation->source = fixed_tile_effect_sprite_commands;
            animation->tpage_abr = BLEND_ADD;
            animation->flags = SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            animation->depth_bias = 6;
        }
    }
}

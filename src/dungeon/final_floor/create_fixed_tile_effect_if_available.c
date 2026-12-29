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


/* While the ending flag is clear, loads its data and creates an additive sprite at the center of tile (32, 32). */
void create_fixed_tile_effect_if_available(void) {
    ObjectPosition *position;
    ObjectNodeHeader *object;
    SpriteFrameState *animation;

    if (test_resident_bit(F_end_ending) == 0) {
        file_load_com(&fixed_tile_effect_resource_desc);
        object = allocate_flagged_object_node(NODE_WITH_SPRITE);
        if (object != NULL) {
            object->update_callback = &pulse_and_fade_fixed_tile_effect;
            register_node(object, draw_linked_sprites_clipped);
            position = object->position;
            position->x.w.i = 0x820;
            position->y.w.i = 0x820;
            position->z.w.i = get_tile_base_height_at_coordinates(position->x.w.i, 0x820);
            animation = object->sprite;
            animation->scale_x = animation->scale_y = ONE;
            animation->source = fixed_tile_effect_sprite_commands;
            animation->tpage_abr = BLEND_ADD;
            animation->flags = SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            animation->depth_bias = 6;
        }
    }
}

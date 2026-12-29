#include "common.h"
#include "engine/node/registration.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_moving_views.h"
#include "engine/graphics.h"
#include "engine/node/allocation.h"
#include "dungeon/monster/manoeva.h"
#include "dungeon/effect.h"





/* Create a sprite that shares the owner's palette and animation resource and tracks its position and action for
 * terrain scaling. */
void create_terrain_scaled_actor_effect(ObjectNodeHeader *source, s16 *facing, u8 *action, u16 *flags) {
    void *allocation_head_address;
    ObjectNodeHeader **allocation_head;
    SpriteFrameState *render_data;
    ManoevaTerrainEffectBody *effect_state;
    ObjectNodeHeader *effect;

    allocation_head_address = source;
    allocation_head = allocation_head_address;
    effect = allocate_list_node(NODE_ANIMATION, allocation_head);
    if (effect != NULL) {
        render_data = effect->sprite;
        effect_state = NODE_BODY(effect);
        effect->update_callback = &update_terrain_scaled_actor_effect;
        effect_state->owner_sprite =  source->sprite;
        effect_state->owner_position =  source->position;
        render_data->scale_x = render_data->scale_y = ONE;
        render_data->color.word = COLOR_NEUTRAL;
        render_data->animation_resource = effect_state->owner_sprite->animation_resource;
        render_data->clut = effect_state->owner_sprite->clut;
        effect->position->x.w.i =
            source->position->x.w.i;
        effect->position->y.w.i =
            source->position->y.w.i;
        effect->position->z.w.i =
            source->position->z.w.i;
        select_sprite_entry(render_data, MANOEVA_TERRAIN_GROUP, 0);
        register_node(effect, draw_linked_sprites_with_zero_depth_adjustment);
        effect_state->owner_facing = facing;
        effect_state->owner_action = action;
        effect_state->owner_action_state_flags = flags;
        effect_state->owner_node = source;
        effect_state->base_scale = ONE;
    }
}

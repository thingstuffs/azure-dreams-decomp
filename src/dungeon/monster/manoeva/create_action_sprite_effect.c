#include "common.h"
#include "engine/node/registration.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/monster/manoeva/action_sprite_effect.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_moving_views.h"
#include "engine/node/allocation.h"
#include "dungeon/monster/manoeva.h"

/* Creates an effect from the source and initializes its sprite and callbacks. */
void create_action_sprite_effect(ObjectNodeHeader *parent) {
    SpriteFrameState *sprite;
    ActionSpriteEffectBody *effect_data;
    ObjectNodeHeader *effect;

    effect = allocate_list_node(NODE_WITH_ANIMATION, &parent->next);
    if (effect != 0) {
        sprite = effect->sprite;
        effect->update_callback = &copy_linked_position_and_check_status;
        effect_data = NODE_BODY(effect);
        effect_data->source = parent->sprite;
        effect_data->linked_position = parent->position;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->color.word = COLOR_NEUTRAL;
        sprite->clut -= CLUT_ROWS(2);
        sprite->flags = sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        sprite->animation_resource = effect_data->source->animation_resource;
        select_sprite_entry(sprite, 0x44, 0);
        register_node(effect, project_sprite_chain);
    }
}

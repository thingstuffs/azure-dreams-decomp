#include "common.h"
#include "engine/node/registration.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/monster/manoeva/action_sprite_effect.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "records/Rec_D_80082E80.h"
#include "shared/dungeon_moving_views.h"
#include "engine/node/allocation.h"
#include "dungeon/monster/manoeva.h"

/* Creates an effect from the source and initializes its sprite and callbacks. */
void create_action_sprite_effect(ObjectNodeHeader *source) {
    SpriteFrameState *sprite;
    ActionSpriteEffectBody *effect_data;
    ObjectNodeHeader *effect;

    effect = allocate_list_node(0x112, &source->next);
    if (effect != 0) {
        sprite = effect->sprite;
        effect->update_callback = &copy_linked_position_and_check_status;
        effect_data = NODE_BODY(effect);
        effect_data->source = source->sprite;
        effect_data->linked_position = source->position;
        sprite->scale_y = 0x1000;
        sprite->scale_x = 0x1000;
        sprite->color.word = 0x808080;
        sprite->clut = (u16) (sprite->clut - 0x80);
        sprite->flags = (u16) (sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
        sprite->animation_resource = effect_data->source->animation_resource;
        select_sprite_entry(sprite, 0x44, 0);
        register_node(effect, project_sprite_chain);
    }
}

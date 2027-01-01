#include "common.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "dungeon/effect/screen.h"
#include "dungeon/item/effect.h"
#include "engine/node.h"
#include "dungeon/item_callbacks_api.h"
#include "dungeon/item/return_magic_sprite_data.h"
#include "shared/actor_property_flags.h"

/* Starts the Return Magic ascent at the source's position, unlinking the source and holding its motion. Returns the
 * effect, or NULL. */
ObjectNodeHeader *create_return_magic_ascent_effect(ObjectNodeHeader *source) {
    ObjectNodeHeader *entity;
    ObjectPosition *source_position;
    ObjectPosition *position;
    SpriteFrameState *config;
    ReturnMagicAscentBody *fade;
    ActorRecord *source_actor;

    entity = alloc_list_node(NODE_SPRITE, &source->next);
    if (entity != NULL) {
        unlink_node(source);
        retire_first_tracked_effect_by_owner(source);
        entity->update_callback = update_return_magic_ascent;
        register_node(entity, project_sprite_chain);

        source_position = source->position;
        position = entity->position;
        position->x.w.i = source_position->x.w.i;
        position->y.w.i = source_position->y.w.i;
        position->z.w.i = source_position->z.w.i;

        config = entity->sprite;
        config->tpage_abr = BLEND_ADD;
        config->source = return_magic_sprite_data;
        config->scale_y = ONE;
        config->color.word = COLOR_NEUTRAL;
        config->scale_x = ONE;
        source_actor = NODE_BODY(source);
        config->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        fade = NODE_BODY(entity);
        fade->ascent_clock = 0x10;
        fade->owner = source_actor;
        source_actor->creature.property_flags |= ACTOR_MOTION_HELD;
    }
    return entity;
}

#include "shared/entity_height_offsets.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "engine/node/allocation.h"
#include "dungeon/effect/mesh.h"
#include "slus.h"
#include "engine/node/registration.h"


#include "dungeon/effect/sprite/shared_entries.h"

/*
 * Allocates type 0x212 with handler D_8002548C and gray shared_effect_sprite_entries sprite data at scale 0x1800.
 * Copies the supplied position with half the owner height offset subtracted from Z and registers
 * sprite projection.
 */
void create_owner_offset_sprite_effect(PlacedEffectSpellBody *owner, ObjectPosition *position)
{
    ObjectPosition *effect_pos;
    SpriteFrameState *sprite;
    ObjectNodeHeader *effect;
    OwnerLinkedSpriteEffectBody *body;

    effect = allocate_list_node(0x212, &scene_object_list_anchor.next);
    if (effect != NULL) {
        s32 zero;
        s32 color;
        SpriteSourceEntry *sprite_data = shared_effect_sprite_entries;

        effect->update_callback = D_8002548C;
        color = 0x80;

        sprite = effect->sprite;
        zero = 0;

        body = NODE_BODY(effect);
        body->owner = owner;
        sprite->color.c.b = color;
        sprite->color.c.g = color;
        sprite->color.c.r = color;
        select_record_entry_and_value(sprite, sprite_data, zero);
        sprite->scale_y = 0x1800;
        sprite->scale_x = 0x1800;
        sprite->flags = sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        sprite->tpage_abr = sprite->tpage_abr | 0x20;
        effect_pos = effect->position;
        effect_pos->x.v = position->x.v;
        effect_pos->y.v = position->y.v;
        effect_pos->z.v = position->z.v -
            (entity_height_offsets[owner->object->species] >> 1 << 16);
        register_node(effect, project_sprite_chain);
    }
}

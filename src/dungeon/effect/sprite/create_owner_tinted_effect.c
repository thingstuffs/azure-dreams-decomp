#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "m2c_compat.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"
#include "sdk/libc.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/data.h"


void D_800254E0(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);




/* Creates an object with its owner, rendering parameters, and supplied data. */
void *create_owner_tinted_effect(FacingTravelSpell *owner, ObjectPosition *initial_data)
{
    s32 copy_word_2;
    s32 copy_word_3;
    s32 copy_word_0;
    s32 copy_word_1;
    s32 draw_flags;
    s16 render_flags;
    SpriteFrameState *render;
    ObjectNodeHeader *object;
    OwnerTintedEffectBody *state;
    ObjectPosition *object_data;

    object = allocate_flagged_object_node(0x212);
    if (object != NULL) {
        void *call_obj;
        s32 scale;

        state = NODE_BODY(object);
        object->update_callback = D_800254E0;
        state->owner = owner;
        state->elapsed_ticks = 0;
        state->lifetime = owner->duration;
        render = object->sprite;
        render->color.c.b = 0x80;
        render->color.c.g = 0x80;
        render->color.c.r = 0x80;
        render->clut = 0x7E01;
        render->source = tinted_sprite_entries;
        render->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        render->tpage_abr |= 0x20;
        render->flags |= SPRITE_OWN_CLUT;

        render->angle_z = (s16)(rand() % 0x1000);
        call_obj = object;
        scale = 0x400;
        render->scale_y = scale;
        render->scale_x = scale;
        register_node(call_obj, project_sprite_chain);
        object_data = object->position;
        *object_data = *initial_data;
        return object;
    }
    return 0;
}

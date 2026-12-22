#include "common.h"
#include "slus/imports.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "dungeon/effect.h"
#include "dungeon/actor/effect.h"
#include "shared/object_node.h"

/* Fades primitive colors or copies source attributes and propagates completion flags. */
void fade_effect_primitive(SourceLinkedFadeEffectBody *effect, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    u8 blue;
    SpriteFrameState *source_primitive;
    ActorRecord *source_actor;
    ObjectNodeHeader *source_node;

    advance_sprite_animation_and_textures(sprite);
    if (effect->copy_position != 0) {
        sprite->color.c.r = (sprite->color.c.r
            - ((s32) sprite->color.c.r / effect->fade_steps_left));
        sprite->color.c.g = (sprite->color.c.g
            - ((s32) sprite->color.c.g / effect->fade_steps_left));
        blue = sprite->color.c.b - ((s32) sprite->color.c.b / effect->fade_steps_left);
        sprite->color.c.b = blue;
        sprite->depth_bias = ((u16)(sprite->depth_bias)) - 1;
        effect->fade_steps_left--;
        if ((s16)effect->fade_steps_left > 0) {
            return;
        }
    } else {
        source_actor = NODE_BODY(effect->source_node);
        sprite->color.word = source_actor->tail.scratch.common.unk_AC.value;
        source_node = effect->source_node;
        source_primitive = source_node->sprite;
        sprite->scale_x = source_primitive->scale_x;
        sprite->scale_y = source_primitive->scale_y;
        source_node = effect->source_node;
        if (!(source_node->flags & NODE_REMOVE)) {
            return;
        }
    }
    NODE_HEADER(effect)->flags |= NODE_REMOVE;
    object_flag_block.flags |= OBJECT_REMOVE_PENDING;
}

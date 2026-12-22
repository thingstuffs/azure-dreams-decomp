#include "common.h"
#include "slus/imports.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "dungeon/effect.h"
#include "dungeon/actor/effect.h"
#include "shared/object_node.h"

/* Fades primitive colors or copies source attributes and propagates completion flags. */
void fade_effect_primitive(SourceLinkedFadeEffectBody *effect, ObjectPosition *unused, SpriteFrameState *primitive) {
    s16 fade_steps;
    u8 blue;
    SpriteFrameState *source_primitive;
    ActorRecord *source_actor;
    ObjectNodeHeader *source_node;

    advance_sprite_animation_and_textures(primitive);
    if (effect->copy_position != 0) {
        primitive->color.c.r = (u8) (primitive->color.c.r
            - ((s32) primitive->color.c.r / effect->fade_steps_left));
        primitive->color.c.g = (u8) (primitive->color.c.g
            - ((s32) primitive->color.c.g / effect->fade_steps_left));
        blue = primitive->color.c.b - ((s32) primitive->color.c.b / effect->fade_steps_left);
        primitive->color.c.b = blue;
        primitive->depth_bias = (u16) (((u16)(primitive->depth_bias)) - 1);
        fade_steps = (u16) effect->fade_steps_left - 1;
        effect->fade_steps_left = fade_steps;
        if ((fade_steps << 0x10) > 0) {
            return;
        }
    } else {
        source_actor = NODE_BODY(effect->source_node);
        primitive->color.word = source_actor->tail.scratch.common.unk_AC.value;
        source_node = effect->source_node;
        source_primitive = source_node->sprite;
        primitive->scale_x = (u16) source_primitive->scale_x;
        primitive->scale_y = (u16) source_primitive->scale_y;
        source_node = effect->source_node;
        if (!(source_node->flags & NODE_REMOVE)) {
            return;
        }
    }
    NODE_HEADER(effect)->flags = (u16) (NODE_HEADER(effect)->flags | NODE_REMOVE);
    object_flag_block.flags |= OBJECT_REMOVE_PENDING;
}

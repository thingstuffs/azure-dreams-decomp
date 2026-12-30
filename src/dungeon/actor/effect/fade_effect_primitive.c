#include "common.h"
#include "slus/imports.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "dungeon/effect.h"
#include "dungeon/actor/effect.h"
#include "shared/object_node.h"

/* Fades primitive colors or copies source attributes and propagates completion flags. */
void fade_effect_primitive(SourceLinkedFadeEffectBody *effect, ObjectPosition *unused_position,
                           SpriteFrameState *sprite) {
    u8 blue;
    SpriteFrameState *source_sprite;
    ActorRecord *source_actor;
    ObjectNodeHeader *source_node;

    advance_sprite_animation_and_textures(sprite);
    if (effect->copy_position != 0) {
        sprite->color.c.r -= sprite->color.c.r / effect->fade_steps_left;
        sprite->color.c.g -= sprite->color.c.g / effect->fade_steps_left;
        blue = sprite->color.c.b - (sprite->color.c.b / effect->fade_steps_left);
        sprite->color.c.b = blue;
        sprite->depth_bias--;
        effect->fade_steps_left--;
        if (effect->fade_steps_left > 0) {
            return;
        }
    } else {
        source_actor = NODE_BODY(effect->source_node);
        sprite->color.word = source_actor->tail.scratch.salaman.color.word;
        source_node = effect->source_node;
        source_sprite = source_node->sprite;
        sprite->scale_x = source_sprite->scale_x;
        sprite->scale_y = source_sprite->scale_y;
        source_node = effect->source_node;
        if (!(source_node->flags & NODE_REMOVE)) {
            return;
        }
    }
    NODE_MARK_REMOVE(effect);
}

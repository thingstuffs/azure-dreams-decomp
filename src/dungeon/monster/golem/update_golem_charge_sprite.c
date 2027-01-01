#include "common.h"
#include "slus/imports.h"
#include "dungeon/monster/golem.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "engine/scene.h"
#include "engine/graphics.h"
#include "dungeon/monster/golem_frames.h"

/*
 * Keeps an effect sprite at its source, offset by the followed frame's attachment point, while that frame is from
 * golem_charged_direction_frames, playing it, hiding it for a while and replaying it; else removes it.
 */
void update_golem_charge_sprite(CopiedRenderObjectBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    SVECTOR offsets;
    SpriteFrameState *source_sprite;
    s32 frames;
    s32 offset_id;
    struct SpritePartCommand *source_commands;
    s32 phase;
    u16 old_ticks;
    s32 signed_ticks;
    u16 target_flags;

    if (body->owner_sprite->frameTable != golem_charged_direction_frames) {
        NODE_MARK_REMOVE(body);
        return;
    }

    *position = *body->owner_position;

    source_sprite = body->owner_sprite;
    offset_id = GOLEM_EFFECT_ATTACHMENT;
    source_commands = source_sprite->source;
    if (get_sprite_attachment_offset(source_commands, source_sprite,
                                     &offsets, offset_id) != NULL) {
        position->x.w.i += offsets.vx;
        position->y.w.i += offsets.vy;
        position->z.w.i += offsets.vz;
    }

    old_ticks = body->frames;
    phase = body->phase;
    frames = old_ticks + 1;
    body->frames = frames;

    switch (phase) {
    case GOLEM_GLOW_PLAY:
        advance_sprite_animation_and_textures(sprite);
        target_flags = sprite->flags;
        if ((target_flags & SPRITE_ANIM_DONE) == 0) {
            return;
        }
        sprite->flags = target_flags | SPRITE_HIDDEN;
        body->frames = 0;
        body->phase++;
        break;
    case GOLEM_GLOW_HIDDEN:
        signed_ticks = (s16)frames;
        if (signed_ticks < 64) {
            return;
        }
        sprite->flags &= ~SPRITE_HIDDEN;
        select_sprite_entry(sprite, 0x38, 0);
        body->frames = 0;
        body->phase = GOLEM_GLOW_PLAY;
        break;
    }
}

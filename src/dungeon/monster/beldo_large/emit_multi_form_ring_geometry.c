#include "shared/object_node.h"
#include "common.h"
#include "shared/object_flags.h"
#include "engine/node.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/system.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/sprite/ribbon_entries.h"
#include "sdk/memory.h"
#include "shared/audio_commands.h"

/* Fades the effect color while creating two textured rows with copied vertices and cycling texture
 * coordinates. */
void emit_multi_form_ring_geometry(MultiFormSegmentRingBody *animation, ObjectPosition *origin,
                                   SpriteFrameState *sprite) {
    s32 bottom_z;
    u16 sound_tick;
    s32 frame_count;
    s32 color_index;
    s32 vertex_index;
    s32 axis;
    s32 row;
    s32 one;
    s32 top_z;
    ObjectNodeHeader *object;
    RibbonSegmentBody *part;
    SpriteFrameState *segment_sprite;
    ObjectPosition *position;
    SpritePartTexture *texture;
    s32 phase;
    s32 sprite_flags;

    phase = animation->phase;
    switch (phase) {
    case BELDO_RING_FADE_IN:
        sprite->color.c.r =
            (animation->base_r * (50 - animation->phase_timer)) / 10;
        sprite->color.c.g =
            (animation->base_g * (50 - animation->phase_timer)) / 10;
        sprite->color.c.b =
            (animation->base_b * (50 - animation->phase_timer)) / 10;
        animation->phase_timer--;
        if (animation->phase_timer >= 41) {
            break;
        }
        animation->phase++;
        break;

    case BELDO_RING_WAIT_TO_FADE:
        animation->phase_timer++;
        if (animation->phase_timer < 20) {
            break;
        }
        animation->phase_timer = 0;
        animation->phase++;
        break;

    case BELDO_RING_START_FADE:
        animation->phase_timer = 20;
        animation->phase++;
        break;

    case BELDO_RING_FADE_OUT:
        animation->phase_timer--;
        sprite->color.c.r =
            (animation->base_r * animation->phase_timer) / 20;
        sprite->color.c.g =
            (animation->base_g * animation->phase_timer) / 20;
        sprite->color.c.b =
            (animation->base_b * animation->phase_timer) / 20;
        if (animation->phase_timer > 0) {
            break;
        }
        animation->phase++;
        break;

    case BELDO_RING_REMOVE:
        (NODE_HEADER(animation)->flags) |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;
    }

    row = 0;
    one = 1;
    top_z = -32;
    animation->frame_count++;
    for (;;) {
        object = alloc_flagged_object_node(NODE_WITH_SPRITE);
        part = NODE_BODY(object);
        if (object != NULL) {
            part->ticks_left = one;
            part->unk_1A = one;
            object->update_callback = expire_ribbon_segment;
            register_node(object, D_8016E450);

            segment_sprite = object->sprite;
            sprite_flags = segment_sprite->flags;
            segment_sprite->tpage_abr = BLEND_ADD;
            sprite_flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            segment_sprite->flags = sprite_flags;

            position = object->position;
            position->x.v = origin->x.v;
            position->y.v = origin->y.v;
            color_index = 0;
            position->z.v = origin->z.v;
            segment_sprite = object->sprite;
            segment_sprite->scale_x = segment_sprite->scale_y = ONE;
            segment_sprite->color.c.r = segment_sprite->color.c.g = segment_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;

            do {
                part->colors[color_index].c.r = sprite->color.c.r;
                part->colors[color_index].c.g = sprite->color.c.g;
                part->colors[color_index].c.b = sprite->color.c.b;
                color_index++;
            } while (color_index < 4);

            if (row == one) {
                part->colors[0].c.r = part->colors[0].c.g = part->colors[0].c.b =
                    part->colors[1].c.r = part->colors[1].c.g = part->colors[1].c.b = 0;
            }

            segment_sprite->depth_bias = 0;
            memcpy(&part->texture, ribbon_texture_command, sizeof(part->texture));

            texture = &part->texture;
            segment_sprite->source = texture;
            texture->rect.u0 += animation->texture_column * 4;
            texture = segment_sprite->source;
            frame_count = animation->frame_count;
            texture->rect.v0 += (frame_count & 3) << 3;

            for (vertex_index = 0; vertex_index < 4; vertex_index++) {
                for (axis = 0; axis < 3; axis++) {
                    part->vertices[vertex_index][axis] = animation->vertices[vertex_index][axis];
                }
            }

            part->vertices[1][2] = top_z;
            part->vertices[0][2] = top_z;
            bottom_z = -(row << 5);
            part->vertices[3][2] = bottom_z;
            part->vertices[2][2] = bottom_z;
        }
        row++;
        top_z -= 32;
        if (row >= 2) {
            if (animation->phase < BELDO_RING_REMOVE) {
                sound_tick = animation->sound_timer++;
                if ((sound_tick & 0xF) == 1) {
                    play_sound_if_enabled(AUDIO_BELDO_RING);
                }
            }
            break;
        }
    }
}

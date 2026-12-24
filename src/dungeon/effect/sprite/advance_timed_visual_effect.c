#include "shared/sprite_frame_state.h"
/* Timed visual effects, linked sprite copies, and tile fade animation. */
#include "shared/entity.h"
#include "shared/object_node.h"
#include "dungeon/effect/sprite/advance_timed_visual_effect.h"
#include "shared/object_flags.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/effect/screen.h"
#include "shared/monster_ids.h"


/* Keeps both sprite scales at normal size and removes the effect when its countdown ends. */
void expire_effect_at_unit_scale(ParticleCleanupEffectBody *body, ObjectPosition *unused_position, SpriteFrameState *sprite)
{
    s32 remaining_ticks;

    body->timer -= 1;
    sprite->scale_x = ONE;
    sprite->scale_y = ONE;
    remaining_ticks = body->timer;
    particle_update_flag = 1;
    if (remaining_ticks <= 0) {
        NODE_MARK_REMOVE(body);
    }
}

/* Marks the effect for removal and signals that particle state needs updating. */

void finish_timed_visual_effect(MirroredSpriteBody *body) {
    u16 *flags = &NODE_HEADER(body)->flags;

    particle_update_flag = 1;
    /* BYTES: The node's flag halfword is updated through the two bytes before the body pointer. The node header member form changes the generated code. */
    *flags |= NODE_REMOVE;
    object_flag_block.flags |= OBJECT_REMOVE_PENDING;
}

/* Bobs and pulses a substitute sprite while hiding the linked sprite, restoring the linked sprite when
   time expires. */
void advance_timed_visual_effect(ParticleCleanupEffectBody *body, ObjectPosition *position, SpriteFrameState *visual) {
    ActorRecord *object;
    SpriteFrameState *linked_visual;
    s16 ticks_left;

    object = body->target;
    particle_update_flag = 1;
    if (object->species >= MONSTER_WALL_OF_FIRE && object->species <= MONSTER_ROCK) {
        NODE_MARK_REMOVE(body);
        return;
    }

    body->timer--;
    if (body->bob_phase == 0) {
        body->bob_phase = 1;
        position->z.v += -0x20000;
    } else {
        body->bob_phase = 0;
        position->z.v += 0x20000;
    }
    object = body->target;
    linked_visual = NODE_HEADER(object)->sprite;
    visual->flags &= ~SPRITE_HIDDEN;
    linked_visual->flags |= SPRITE_HIDDEN;

    ticks_left = body->timer;
    if (ticks_left < 0x3C) {
        visual->color.c.b = (((0x3C - ticks_left) << 6) / 60) + 0x40;
        visual->color.c.g = (((0x3C - body->timer) << 6) / 60) + 0x40;
        visual->color.c.r = (((0x3C - body->timer) << 6) / 60) + 0x40;
    } else {
        visual->color.c.b = (((ticks_left - 0x3C) << 6) / 60) + 0x40;
        visual->color.c.g = (((body->timer - 0x3C) << 6) / 60) + 0x40;
        visual->color.c.r = (((body->timer - 0x3C) << 6) / 60) + 0x40;
    }

    if (body->timer <= 0) {
        u16 linked_flags;

        NODE_HEADER(body)->flags |= NODE_REMOVE;
        linked_flags = linked_visual->flags;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        linked_visual->flags = linked_flags & ~SPRITE_HIDDEN;
    }
}

/* Inverts a tiled texture mask, draws clipped moving sprites, and fades them in and out before completion. */
void update_tiled_fade_effect(ParticleCleanupEffectBody *effect, ObjectPosition *position, SpriteFrameState *render_state) {
    RECT moving_rect;
    RECT tile_rect;
    s16 draw_pos[2];
    s32 tile_col;
    s32 tile_row;
    s32 pixel_index;
    s16 column_x;
    u32 *buffer_base; /* StoreImage and LoadImage use words, the mask loop edits halfword pixels. */
    u16 *pixel;

    moving_rect = tiled_fade_sprite_clip_rect;
    tile_rect = tiled_fade_initial_tile_rect;
    particle_update_flag = 1;
    if (effect->bob_phase == 0) {
        effect->bob_phase = 1;
        position->z.v -= 0x20000;
    } else {
        effect->bob_phase = 0;
        position->z.v += 0x20000;
    }
    switch (effect->unk_00) {
    case 0:
        tile_col = 0;
        buffer_base = (u32 *)0x80020000;
        column_x = 0x340;
        while (tile_col < 4) {
            for (tile_row = 0; tile_row < 4; tile_row++) {
                tile_rect.x = tile_col * 0x18 + 0x340;
                tile_rect.y = tile_row * 0x15 + 0x154;
                tile_rect.w = 0x18;
                tile_rect.h = 0x15;
                StoreImage(&tile_rect, (buffer_base + 0x5EE8 / sizeof(*buffer_base)));
                while (DrawSync(1) != 0) {
                }

                pixel = (u16 *)(buffer_base + 0x5EE8 / sizeof(*buffer_base));
                for (pixel_index = 0; pixel_index < 0x1F8; pixel_index++) {
                    if (*pixel == 0) {
                        *pixel = -0x1;
                    } else {
                        *pixel = 0;
                    }
                    pixel++;
                }

                LoadImage(&tile_rect, (buffer_base + 0x5EE8 / sizeof(*buffer_base)));
            }

            tile_col++;
            column_x += 0x18;
        }

        effect->unk_00++;
        render_state->flags &= ~SPRITE_HIDDEN;

    /* fallthrough */
    case 1:
        tile_rect.x = 0x340;
        tile_rect.y = 0x100;
        tile_rect.w = 0x60;
        tile_rect.h = 0x54;
        draw_pos[0] = 0x370;
        draw_pos[1] = 0x148;
        draw_transformed_sprite_with_clip_rect(effect->still_child, &tile_rect, draw_pos, 0, 1);

        draw_pos[0] = moving_rect.x + (moving_rect.w >> 1) - 6;
        draw_pos[1] = moving_rect.y + 0x4E - effect->timer / 4;
        draw_transformed_sprite_with_clip_rect(effect->animated_child, &moving_rect, draw_pos, 1, 1);

        if (effect->timer < 0x15) {
            render_state->color.c.b = (effect->timer << 7) / 20;
            render_state->color.c.g = (effect->timer << 7) / 20;
            render_state->color.c.r = (effect->timer << 7) / 20;
        }
        if (effect->timer >= 0x51) {
            render_state->color.c.b = ((0x64 - effect->timer) << 7) / 20;
            render_state->color.c.g = ((0x64 - effect->timer) << 7) / 20;
            render_state->color.c.r = ((0x64 - effect->timer) << 7) / 20;
        }

        if (++effect->timer >= 0x65) {
            effect->timer = 0;
            effect->unk_00++;
            effect->spawner->fade_done = 1;
            NODE_MARK_REMOVE(effect);
        }
        break;
    }

    if (effect->target->species >= MONSTER_WALL_OF_FIRE && effect->target->species <= MONSTER_ROCK) {
        render_state->flags |= SPRITE_HIDDEN;
    }
}

/* Creates a half-scale sprite linked to the owner and target, copying its color and mirroring its
   rotation. */
void create_owner_linked_mirrored_sprite(SpellEffectHeader *spell, ObjectPosition *source_position, SpriteFrameState *source_sprite)
{
    ObjectNodeHeader *node;
    MirroredSpriteBody *body;
    SpriteFrameState *sprite;
    ObjectPosition *position;

    node = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (node != 0) {
        body = NODE_BODY(node);
        body->actor = spell->caster;
        body->target = spell->caster->target;
        body->spell = spell;
        node->update_callback = &finish_timed_visual_effect;
        register_node(node, project_sprite_chain);
        sprite = node->sprite;
        sprite->tpage_abr = BLEND_ADD;
        sprite->depth_bias = 0;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        position = node->position;
        position->x.v = source_position->x.v;
        position->y.v = source_position->y.v;
        position->z.v = source_position->z.v;
        sprite = node->sprite;
        sprite->scale_x = sprite->scale_y = ONE / 2;
        sprite->color.c.r = source_sprite->color.c.r;
        sprite->color.c.g = source_sprite->color.c.g;
        sprite->color.c.b = source_sprite->color.c.b;
        sprite->angle_z = 0x1000 - source_sprite->angle_z;
        body->texture = mirrored_sprite_commands_template;
        sprite->source = &body->texture;
    }
}


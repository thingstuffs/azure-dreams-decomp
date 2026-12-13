#include "shared/sprite_frame_state.h"
/* Timed visual effects, linked sprite copies, and tile fade animation. */
#include "shared/entity.h"
#include "shared/object_node.h"
#include "dungeon/effect/sprite/advance_timed_visual_effect.h"
#include "shared/object_flags.h"
#include "dungeon/effect/sprite.h"


/* Keeps both sprite scales at normal size and removes the effect when its countdown ends. */
void expire_effect_at_unit_scale(ParticleCleanupEffectBody *state, ObjectPosition *unused, SpriteFrameState *scale_data)
{
    s32 remaining_ticks;
    SpriteFrameState *scale = scale_data;

    state->timer -= 1;
    scale->scale_x = 0x1000;
    scale->scale_y = 0x1000;
    remaining_ticks = state->timer;
    particle_update_flag = 1;
    if (remaining_ticks <= 0) {
        NODE_HEADER(state)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

/* Marks the effect for removal and signals that particle state needs updating. */

void finish_timed_visual_effect(MirroredSpriteBody *body) {
    u16 *flags = (u16 *)body - 1;

    particle_update_flag = 1;
    /* BYTES: The node's flag halfword is updated through the two bytes before the body pointer. The node header member form changes the generated code. */
    *flags |= 0x8000;
    object_flag_block.flags |= OBJECT_REMOVE_PENDING;
}

/* Bobs and pulses a substitute sprite while hiding the linked sprite, restoring the linked sprite when
   time expires. */
void advance_timed_visual_effect(ParticleCleanupEffectBody *state, ObjectPosition *position, SpriteFrameState *visual) {
    ActorRecord *object;
    SpriteFrameState *linked_visual;
    s16 ticks_left;

    object = state->target;
    particle_update_flag = 1;
    if ((u32)(object->species - 0x33) < 4U) {
        NODE_HEADER(state)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;
    }

    state->timer--;
    if (state->bob_phase == 0) {
        state->bob_phase = 1;
        position->z.v += -0x20000;
    } else {
        state->bob_phase = 0;
        position->z.v += 0x20000;
    }
    object = state->target;
    linked_visual = NODE_HEADER(object)->sprite;
    visual->flags &= 0xFF7F;
    linked_visual->flags |= 0x80;

    ticks_left = state->timer;
    if (ticks_left < 0x3C) {
        visual->color.c.b = (((0x3C - ticks_left) << 6) / 60) + 0x40;
        visual->color.c.g = (((0x3C - state->timer) << 6) / 60) + 0x40;
        visual->color.c.r = (((0x3C - state->timer) << 6) / 60) + 0x40;
    } else {
        visual->color.c.b = (((ticks_left - 0x3C) << 6) / 60) + 0x40;
        visual->color.c.g = (((state->timer - 0x3C) << 6) / 60) + 0x40;
        visual->color.c.r = (((state->timer - 0x3C) << 6) / 60) + 0x40;
    }

    if (state->timer <= 0) {
        u16 linked_flags;

        NODE_HEADER(state)->flags |= NODE_REMOVE;
        linked_flags = linked_visual->flags;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        linked_visual->flags = linked_flags & 0xFF7F;
    }
}

/* Inverts a tiled texture mask, draws clipped moving sprites, and fades them in and out before completion. */
void update_tiled_fade_effect(ParticleCleanupEffectBody *effect, ObjectPosition *offset_state, SpriteFrameState *render_state) {
    RECT moving_rect;
    RECT tile_rect;
    s16 draw_pos[2];
    s32 tile_col;
    s32 tile_row;
    s32 pixel_index;
    s32 rounded_frame;
    s32 y_offset;
    s32 stage;
    s32 offset_applied;
    s16 column_x;
    s16 tile_x;
    s16 tile_y;
    u16 fill_pixel;
    u32 *buffer_base; /* StoreImage and LoadImage use words, the mask loop edits halfword pixels. */
    s32 frame;
    s16 next_frame;
    u16 *pixel;

    moving_rect = D_80024028;
    tile_rect = tiled_fade_initial_tile_rect;
    offset_applied = effect->bob_phase;
    particle_update_flag = 1;
    if (offset_applied == 0) {
        effect->bob_phase = 1;
        offset_state->z.v += -0x20000;
    } else {
        effect->bob_phase = 0;
        offset_state->z.v += 0x20000;
    }
    stage = effect->unk_00;
    switch (stage) {
    case 0:
        tile_col = 0;
        buffer_base = (u32 *)0x80020000;
        fill_pixel = 0xFFFF;
        column_x = 0x340;
        do {
            tile_row = 0;
            tile_x = column_x;
            tile_y = 0x154;
            do {
                tile_rect.x = tile_x;
                tile_rect.y = tile_y;
                tile_rect.w = 0x18;
                tile_rect.h = 0x15;
                StoreImage(&tile_rect, (buffer_base + 0x5EE8 / sizeof(*buffer_base)));
                do {
                } while (DrawSync(1) != 0);

                pixel = (u16 *)(buffer_base + 0x5EE8 / sizeof(*buffer_base));
                pixel_index = 0;
                do {
                    if (*pixel == 0) {
                        *pixel = fill_pixel;
                    } else {
                        *pixel = 0;
                    }
                    pixel_index++;
                    pixel++;
                } while (pixel_index < 0x1F8);

                LoadImage(&tile_rect, (buffer_base + 0x5EE8 / sizeof(*buffer_base)));
                tile_row++;
                tile_y += 0x15;
            } while (tile_row < 4);

            tile_col++;
            column_x += 0x18;
        } while (tile_col < 4);

        effect->unk_00++;
        render_state->flags &= 0xFF7F;

    case 1:
        tile_rect.x = 0x340;
        tile_rect.y = 0x100;
        tile_rect.w = 0x60;
        tile_rect.h = 0x54;
        draw_pos[0] = 0x370;
        draw_pos[1] = 0x148;
        draw_transformed_sprite_with_clip_rect(effect->still_child, &tile_rect, draw_pos, 0, 1);

        draw_pos[0] = moving_rect.x + (moving_rect.w >> 1) - 6;
        rounded_frame = effect->timer;
        y_offset = (rounded_frame / 4) - 0x4E;
        draw_pos[1] = moving_rect.y - y_offset;
        draw_transformed_sprite_with_clip_rect(effect->animated_child, &moving_rect, draw_pos, 1, 1);

        frame = effect->timer;
        if (frame < 0x15) {
            render_state->color.c.b = (frame << 7) / 20;
            render_state->color.c.g = (effect->timer << 7) / 20;
            render_state->color.c.r = (effect->timer << 7) / 20;
        }
        if (effect->timer >= 0x51) {
            render_state->color.c.b = ((0x64 - effect->timer) << 7) / 20;
            render_state->color.c.g = ((0x64 - effect->timer) << 7) / 20;
            render_state->color.c.r = ((0x64 - effect->timer) << 7) / 20;
        }

        next_frame = (u16)effect->timer + 1;
        effect->timer = next_frame;
        if (next_frame >= 0x65) {
            effect->timer = 0;
            effect->unk_00++;
            effect->spawner->fade_done = 1;
            NODE_HEADER(effect)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
        break;
    }

    if ((u32)(effect->target->species - 0x33) < 4U) {
        render_state->flags |= 0x80;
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

    node = allocate_flagged_object_node(0x212);
    if (node != 0) {
        body = NODE_BODY(node);
        body->actor = spell->caster;
        body->target = spell->caster->target;
        body->spell = spell;
        node->update_callback = &finish_timed_visual_effect;
        register_node(node, project_sprite_chain);
        sprite = node->sprite;
        sprite->tpage_abr = 0x20;
        sprite->depth_bias = 0;
        sprite->flags |= 0xC;
        position = node->position;
        position->x.v = source_position->x.v;
        position->y.v = source_position->y.v;
        position->z.v = source_position->z.v;
        sprite = node->sprite;
        sprite->scale_y = 0x800;
        sprite->scale_x = 0x800;
        sprite->color.c.r = source_sprite->color.c.r;
        sprite->color.c.g = source_sprite->color.c.g;
        sprite->color.c.b = source_sprite->color.c.b;
        sprite->angle_z = 0x1000 - source_sprite->angle_z;
        body->texture = mirrored_sprite_commands_template;
        sprite->source = &body->texture;
    }
}


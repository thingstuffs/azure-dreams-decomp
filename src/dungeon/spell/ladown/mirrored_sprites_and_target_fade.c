#include "shared/sprite_frame_state.h"
/* Timed visual effects, linked sprite copies, and tile fade animation. */
#include "shared/entity.h"
#include "shared/object_node.h"
#include "dungeon/spell/ladown/mirrored_sprites_and_target_fade.h"
#include "shared/object_flags.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/effect/screen.h"
#include "shared/monster_ids.h"
#include "shared/direction.h"

/* Keeps both sprite scales at normal size and removes the effect when its countdown ends. */
void expire_effect_at_unit_scale(ParticleCleanupEffectBody *body, ObjectPosition *unused_position,
                                 SpriteFrameState *sprite) {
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

/* Removes the mirrored sprite on its first update and reports that a part is still alive. */

void remove_mirrored_sprite(MirroredSpriteBody *body) {
    particle_update_flag = 1;
    NODE_SET_REMOVE(body);
    object_flag_block.flags |= OBJECT_REMOVE_PENDING;
}

/* Bobs and pulses a stand-in sprite while the target is hidden, then shows the target again; for wall and rock
 * monsters it is removed at once. */
void bob_substitute_sprite_over_target(ParticleCleanupEffectBody *body, ObjectPosition *position,
                                       SpriteFrameState *sprite) {
    ActorRecord *target;
    SpriteFrameState *linked_visual;
    s16 ticks_left;

    target = body->target;
    particle_update_flag = 1;
    if (target->creature.species >= MONSTER_WALL_OF_FIRE && target->creature.species <= MONSTER_ROCK) {
        NODE_MARK_REMOVE(body);
        return;
    }

    body->timer--;
    if (body->bob_phase == BOB_NEXT_UP) {
        body->bob_phase = BOB_NEXT_DOWN;
        position->z.v += WORLD_UNITS(-2);
    } else {
        body->bob_phase = BOB_NEXT_UP;
        position->z.v += WORLD_UNITS(2);
    }
    target = body->target;
    linked_visual = NODE_HEADER(target)->sprite;
    sprite->flags &= ~SPRITE_HIDDEN;
    linked_visual->flags |= SPRITE_HIDDEN;

    ticks_left = body->timer;
    if (ticks_left < 60) {
        sprite->color.c.b = (((60 - ticks_left) << 6) / 60) + 0x40;
        sprite->color.c.g = (((60 - body->timer) << 6) / 60) + 0x40;
        sprite->color.c.r = (((60 - body->timer) << 6) / 60) + 0x40;
    } else {
        sprite->color.c.b = (((ticks_left - 60) << 6) / 60) + 0x40;
        sprite->color.c.g = (((body->timer - 60) << 6) / 60) + 0x40;
        sprite->color.c.r = (((body->timer - 60) << 6) / 60) + 0x40;
    }

    if (body->timer <= 0) {
        u16 linked_flags;

        NODE_HEADER(body)->flags |= NODE_REMOVE;
        linked_flags = linked_visual->flags;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        linked_visual->flags = linked_flags & ~SPRITE_HIDDEN;
    }
}

/* ParticleCleanupEffectBody.phase sequences the mask and child draws in update_tiled_fade_effect. */
enum TiledFadePhase {
    TILED_FADE_INVERT_MASK = 0, /* Invert the mask in texture memory and reveal the sprite */
    TILED_FADE_DRAW = 1, /* Redraw both children while the sprite fades in, holds and fades out */
    TILED_FADE_DONE = 2, /* Signal fade_done to the spawner and remove the node */
};

/* Inverts a texture mask, then keeps drawing its two child sprites into texture memory while this sprite fades in,
 * holds and fades out. */
void update_tiled_fade_effect(ParticleCleanupEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    RECT moving_rect;
    RECT tile_rect;
    s16 draw_pos[2];
    s32 tile_col;
    s32 tile_row;
    s32 pixel_index;
    s16 column_x;
    u16 *pixel;

    moving_rect = tiled_fade_sprite_clip_rect;
    tile_rect = tiled_fade_initial_tile_rect;
    particle_update_flag = 1;
    if (effect->bob_phase == BOB_NEXT_UP) {
        effect->bob_phase = BOB_NEXT_DOWN;
        position->z.v -= WORLD_UNITS(2);
    } else {
        effect->bob_phase = BOB_NEXT_UP;
        position->z.v += WORLD_UNITS(2);
    }
    switch (effect->phase) {
    case TILED_FADE_INVERT_MASK:
        tile_col = 0;
        column_x = 832;
        while (tile_col < FADE_TILE_COLUMNS) {
            for (tile_row = 0; tile_row < FADE_TILE_ROWS; tile_row++) {
                tile_rect.x = tile_col * FADE_TILE_WIDTH + 832;
                tile_rect.y = tile_row * FADE_TILE_HEIGHT + 340;
                tile_rect.w = FADE_TILE_WIDTH;
                tile_rect.h = FADE_TILE_HEIGHT;
                StoreImage(&tile_rect, (u32 *)tiled_fade_pixels);
                while (DrawSync(GPU_SYNC_POLL) != 0) {
                }

                pixel = tiled_fade_pixels;
                for (pixel_index = 0; pixel_index < FADE_TILE_PIXELS; pixel_index++) {
                    if (*pixel == FADE_MASK_CLEAR) {
                        *pixel = -0x1;
                    } else {
                        *pixel = FADE_MASK_CLEAR;
                    }
                    pixel++;
                }

                LoadImage(&tile_rect, (u32 *)tiled_fade_pixels);
            }

            tile_col++;
            column_x += FADE_TILE_WIDTH;
        }

        effect->phase++;
        sprite->flags &= ~SPRITE_HIDDEN;

    /* fallthrough */
    case TILED_FADE_DRAW:
        tile_rect.x = 832;
        tile_rect.y = 256;
        tile_rect.w = 96;
        tile_rect.h = 84;
        draw_pos[0] = 0x370;
        draw_pos[1] = 0x148;
        draw_transformed_sprite_with_clip_rect(effect->still_child, &tile_rect, draw_pos, CLIP_KEEP_BACKGROUND,
                                               CLIP_SET_PRIORITY);

        draw_pos[0] = moving_rect.x + (moving_rect.w >> 1) - 6;
        draw_pos[1] = moving_rect.y + 0x4E - effect->timer / 4;
        draw_transformed_sprite_with_clip_rect(effect->animated_child, &moving_rect, draw_pos, CLIP_CLEAR_BACKGROUND,
                                               CLIP_SET_PRIORITY);

        if (effect->timer < 21) {
            sprite->color.c.b = (effect->timer << 7) / 20;
            sprite->color.c.g = (effect->timer << 7) / 20;
            sprite->color.c.r = (effect->timer << 7) / 20;
        }
        if (effect->timer >= 81) {
            sprite->color.c.b = ((100 - effect->timer) << 7) / 20;
            sprite->color.c.g = ((100 - effect->timer) << 7) / 20;
            sprite->color.c.r = ((100 - effect->timer) << 7) / 20;
        }

        if (++effect->timer >= 101) {
            effect->timer = 0;
            effect->phase++;
            effect->spawner->fade_done = 1;
            NODE_MARK_REMOVE(effect);
        }
        break;
    }

    if (effect->target->creature.species >= MONSTER_WALL_OF_FIRE && effect->target->creature.species <= MONSTER_ROCK) {
        sprite->flags |= SPRITE_HIDDEN;
    }
}

/* Give the half-scale sprite the spell sprite's position and color and the opposite z rotation.
 * Save the caster and its target, if any. */
void create_owner_linked_mirrored_sprite(SpellEffectHeader *spell, ObjectPosition *source_position,
                                         SpriteFrameState *source_sprite) {
    ObjectNodeHeader *node;
    MirroredSpriteBody *body;
    SpriteFrameState *sprite;
    ObjectPosition *position;

    node = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (node != NULL) {
        body = NODE_BODY(node);
        body->actor = spell->caster;
        body->target = spell->caster->creature.target;
        body->spell = spell;
        node->update_callback = &remove_mirrored_sprite;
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
        sprite->angle_z = ANGLE_FULL_TURN - source_sprite->angle_z;
        body->texture = mirrored_sprite_commands_template;
        sprite->source = &body->texture;
    }
}

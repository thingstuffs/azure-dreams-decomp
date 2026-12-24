#include "dungeon/effect/particle.h"
#include "dungeon/effect/screen.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "sdk/libc.h"
#include "sdk/libgpu.h"
#include "shared/object_node_flags.h"
#include "shared/audio_commands.h"
/* Staged target effects, moving sprite fades, linked quad rendering, and five-point animation. */
#include "shared/object_flags.h"
#include "dungeon/effect/particle/advance_motion_and_fade_sprite.h"
#include "shared/entity.h"
#include "modules/dungeon_native_abi.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/dungeon_status.h"
#include "shared/dungeon_moving_views.h"
#include "shared/dungeon_effect_views.h"
#include "shared/animation_views.h"
#include "sdk/libgpu_packets.h"
#include "engine/scene.h"
#include "sdk/libgte.h"
#include "dungeon/system.h"
#include "dungeon/effect/sprite/moving_entries.h"
#include "dungeon/effect/sprite/rotating_entries.h"
#include "dungeon/effect/sprite/shared_entries.h"
#include "dungeon/level/movement_limits.h"
#include "shared/slus_callbacks.h"


/* The module's entry pointer, the first word of its read-only data. The state table of the switch below
 * follows it, and then the code. */
void (*const dungeon_1876800_entry)(FadingProjectileSpellBody *, ObjectPosition *) = run_fading_sprite_projectile;

/* spell.phase of the spell. */
enum FadingSpriteSpellPhase {
    FADING_SPRITE_SPELL_WAIT_RELEASE = 0, /* wait until the caster lets the spell go, then aim */
    FADING_SPRITE_SPELL_FLY = 1, /* fly for eight ticks */
    FADING_SPRITE_SPELL_ARRIVE = 2, /* wait ten ticks, then create the jittering parts; without a target go to the end */
    FADING_SPRITE_SPELL_HIT = 3, /* create quads, wait eight ticks, do the damage */
    FADING_SPRITE_SPELL_SCATTER = 4, /* throw a particle a tick for ten ticks */
    FADING_SPRITE_SPELL_WAIT_PARTS = 5, /* wait until no part is left, then remove */
};

/* Updates a staged movement effect, spawning particles and applying its final action. */
void run_fading_sprite_projectile(FadingProjectileSpellBody *action, ObjectPosition *motion_arg)
{
    ActorRecord *object;
    SpriteFrameState *owner;
    ObjectNodeHeader *object_base;
    ObjectNodeHeader *effect;
    SpriteFrameState *sprite;
    JitteringFivePointEffect *body;
    EffectRecord *particle_data;
    SpriteFrameState *model;
    SVECTOR coord_offset;
    s32 state;
    s32 index;
    s16 target_height;
    s32 height_limit;
    s32 timer;
    s32 next_timer;
    s32 velocity;
    s32 x_position;
    s32 quotient;
    s32 velocity_2;
    s16 y_position;
    object = action->spell.caster;
    state = action->spell.phase;
    owner = NODE_HEADER(object)->sprite;
    object_base = NODE_HEADER(object);

    if (state != FADING_SPRITE_SPELL_WAIT_RELEASE && state != FADING_SPRITE_SPELL_WAIT_PARTS) {
        s32 frame_index;
        u16 flags;

        for (index = 7; index >= 0; index--) {
            ObjectNodeHeader *particle = allocate_list_node(0x312, &scene_object_list_anchor.next);

            if (particle != 0) {
                void *effect_type;
                AnimationFrameEntry *frame;
                void *source;

                particle_data = NODE_BODY(particle);
                sprite = particle->sprite;
                effect_type = advance_motion_and_fade_sprite;

                particle->update_callback = effect_type;
                particle->position->x.v =
                    motion_arg->x.v +
                    (((rand() & 0x1FF) - 255) << 13);
                particle->position->y.v =
                    motion_arg->y.v +
                    (((rand() & 0x1FF) - 255) << 13);
                particle->position->z.v =
                    motion_arg->z.v -
                    (((rand() & 0x1FF) - 255) << 14) +
                    0xFFE00000;
                flags = sprite->flags;
                sprite->scale_y = ONE / 2;
                sprite->scale_x = ONE / 2;
                flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                sprite->flags = flags;
                if (index & 1) {
                    void *texture;

                    sprite->tpage_abr = BLEND_ADD;
                    texture = shared_sprite_entries;
                    sprite->color.word = 0x00404040;
                    sprite->frame_entry = texture;
                    particle_data->fade_step = 16;
                } else {
                    void *texture;

                    sprite->tpage_abr = BLEND_ADD_QUARTER;

                    texture = rotating_particle_sprite_entries;
                    sprite->frame_entry = texture;
                    sprite->color.word = 0x00282828;
                    particle_data->fade_step = 8;
                }

                frame = sprite->frame_entry;
                source = frame->source;
                sprite->frame_index = 0;
                sprite->frame_ticks = 0;
                sprite->source = source;
                particle_data->owner = action;
                frame_index = rand() & 3;
                particle_data->timer = frame_index;
                particle_data->state = 0;
            }
        }
        state = action->spell.phase;
    }
    switch (state) {
    case FADING_SPRITE_SPELL_WAIT_RELEASE:
        if ((action->spell.context[0] & ACTION_SPELL_RELEASED) == 0) {
            return;
        }
        if (object->target == 0) {
            object->target_tile_x = owner->tile_x;
            object->target_tile_y = owner->tile_y;
        } else {
            sprite = NODE_HEADER(object->target)->sprite;
            object->target_tile_x = sprite->tile_x;
            object->target_tile_y = sprite->tile_y;
        }
        model = object_base->sprite;
        if (resolve_record_orientation_or_fallback(model->source, model, &coord_offset, 0) == 0) {
            coord_offset.vx = coord_offset.vy = coord_offset.vz = 0;
        }
        motion_arg->x.w.i = object_base->position->x.w.i
            + coord_offset.vx;
        motion_arg->y.w.i = object_base->position->y.w.i
            + coord_offset.vy;
        motion_arg->z.w.i = object_base->position->z.w.i
            + coord_offset.vz;
        action->wait_ticks = 8;

        velocity = object->target_tile_x;
        velocity <<= 6;
        x_position = (u16)motion_arg->x.w.i;
        x_position -= TILE_SIZE / 2;
        velocity -= x_position;
        motion_arg->velocity_x.w.i = velocity;

        quotient = motion_arg->velocity_x.v / action->wait_ticks;
        motion_arg->velocity_x.v = quotient;

        velocity_2 = object->target_tile_y;
        velocity_2 <<= 6;
        y_position = motion_arg->y.w.i;
        y_position -= TILE_SIZE / 2;
        motion_arg->velocity_y.w.i = velocity_2 - y_position;

        quotient = motion_arg->velocity_y.v / action->wait_ticks;
        motion_arg->velocity_y.v = quotient;
        height_limit = (s16)(object_base->position->z.w.i - 48);
        target_height = sample_terrain_surface_height(motion_arg->x.w.i, motion_arg->y.w.i, height_limit);
        motion_arg->velocity_z.w.i = target_height - motion_arg->z.w.i;
        motion_arg->velocity_z.v /= action->wait_ticks;
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        action->spell.phase++;
        return;

    case FADING_SPRITE_SPELL_FLY:
    {
        motion_arg->x.v += motion_arg->velocity_x.v;
        motion_arg->y.v += motion_arg->velocity_y.v;
        motion_arg->z.v += motion_arg->velocity_z.v;
        timer = --action->wait_ticks;
        next_timer = 10;
        if (timer > 0) {
            return;
        }
        action->wait_ticks = next_timer; action->spell.phase++;
        return;
    }

    case FADING_SPRITE_SPELL_ARRIVE:
    {
        action->wait_ticks--;
        if (action->wait_ticks > 0) {
            return;
        }
        if (object->target == 0) {
            action->spell.phase = FADING_SPRITE_SPELL_WAIT_PARTS;
            return;
        }

        for (index = 8; index >= 0; index -= 4) {
            effect = allocate_list_node(0x201, &scene_object_list_anchor.next);
            if (effect != 0) {
                body = NODE_BODY(effect);
                effect->update_callback = animate_jittering_five_point_effect;
                body->timer48 = index;
                body->points[0].x = motion_arg->x.w.i;
                body->points[0].y = motion_arg->y.w.i;
                body->points[0].z = motion_arg->z.w.i;
                body->width_divisor = 3;
                body->owner = action;
                body->state4A = 0;
            }
        }
        next_timer = 8;
        action->wait_ticks = next_timer; action->spell.phase++;
        return;
    }

    case FADING_SPRITE_SPELL_HIT:
        if (action->wait_ticks < 6) {
            effect = allocate_list_node(0x201, &scene_object_list_anchor.next);
            if (effect != 0) {
                body = NODE_BODY(effect);
                effect->update_callback = fade_packed_object_color_to_zero;
                register_node(effect, project_linked_shape_quads);
                body->points[0].x =
                    motion_arg->x.w.i + (rand() & 0x3F) - 32;
                body->points[0].y =
                    motion_arg->y.w.i + (rand() & 0x3F) - 32;
                body->points[0].z = motion_arg->z.w.i;
                body->tpage = GetTPage(0, 3, 0x2C0, 0x100);
                body->value34 = 0x00707070;
                if (action->wait_ticks & 1) {
                    body->tex_u = 0xA0;
                    body->tex_v = 0;
                } else {
                    body->tex_u = 0x80;
                    body->tex_v = 32;
                }
                body->tex_width = 0xBF;
                body->tex_height = 0x1F;
                body->clut = GetClut(0xA0, 0x1F7);
                body->width_divisor = 6;
                for (index = 1; index < 5; index++) {
                    body->points[index].x = body->points[index - 1].x + rand() % 159 - 80;
                    body->points[index].y = body->points[index - 1].y + rand() % 159 - 80;
                    body->points[index].z = body->points[index - 1].z - ((rand() & 0x1F) + 20);
                }
                body->owner = action;
                body->state4A = 0;
            }
        }
        action->wait_ticks--;
        if (action->wait_ticks > 0) {
            return;
        }
        if (object->target != 0) {
            apply_attack_power_and_element_effects(object->target, 10,
                          action->spell.variant, 4,
                          object->facing, object, 2);
        }
        next_timer = 10;
        action->wait_ticks = next_timer; action->spell.phase++;
        return;

    case FADING_SPRITE_SPELL_SCATTER:
    {
        effect = allocate_list_node(0x312, &scene_object_list_anchor.next);
        if (effect != 0) {
            AnimationFrameEntry *frame;
            void *source;

            particle_data = NODE_BODY(effect);
            sprite = effect->sprite;
            effect->update_callback = advance_motion_and_fade_sprite;
            effect->position->x.v =
                motion_arg->x.v +
                (((rand() & 0x1FF) - 255) << 13);
            effect->position->y.v =
                motion_arg->y.v +
                (((rand() & 0x1FF) - 255) << 13);
            effect->position->z.v =
                motion_arg->z.v -
                ((rand() & 0x1FF) << 12) + 0xFFE00000;
            sprite->scale_y = 3072;
            sprite->scale_x = 3072;
            sprite->tpage_abr = BLEND_ADD;
            sprite->frame_entry = moving_sprite_entries;
            sprite->color.word = COLOR_NEUTRAL;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            particle_data->fade_step = 8;

            frame = sprite->frame_entry;
            source = frame->source;
            sprite->frame_index = 0;
            sprite->frame_ticks = 0;
            sprite->source = source;
            particle_data->owner = action;
            particle_data->timer = rand() & 3;
            particle_data->state = 0;
        }
        action->wait_ticks--;
        if (action->wait_ticks > 0) {
            return;
        }
        action->spell.phase++;
        return;
    }

    case FADING_SPRITE_SPELL_WAIT_PARTS:
    {
        s32 finish_flags;

        finish_flags = (s16)action->flags;
        if (finish_flags & 0x8000) {
            action->flags &= 0x7FFF;
            return;
        }
        g_dungeon_status.active_actor = 0;
        NODE_MARK_REMOVE(action);
    }
    }
}

/* Updates the effect's motion, waits for its timer, then fades its sprite to
 * black and marks the effect (header and global flags) finished. */
void advance_motion_and_fade_sprite(EffectRecord *effect, ObjectPosition *motion, SpriteFrameState *sprite) {
    FadingProjectileSpellBody *owner = effect->owner;
    s32 z_velocity;
    u8 brightness;

    owner->flags |= 0x8000;

    z_velocity = motion->velocity_z.v;
    if (z_velocity != 0) {
        z_velocity -= 0x20000;
    }
    motion->velocity_z.v = z_velocity;
    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;

    switch (effect->state) {
    case 0:
        effect->timer--;
        if (effect->timer <= 0) {
            register_node(NODE_HEADER(effect), project_sprite_chain);
            effect->state += 1;
        }
        break;

    case 1:
        advance_sprite_animation_and_textures(sprite);
        if (sprite->flags & SPRITE_ANIM_DONE) {
            sprite->frame_index = 0;
            sprite->frame_ticks = 0;
        }
        if (sprite->color.c.r <= effect->fade_step) {
            sprite->color.word = 0;
            NODE_MARK_REMOVE(effect);
            return;
        }
        brightness = sprite->color.c.b - effect->fade_step;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
        break;
    }
}


/* Project linked shapes and queue four textured quads for each visible shape. */
s32 project_linked_shape_quads(void *shape_data)
{
    u16 points[5][2];
    s32 half_width;
    FivePointProjectionBody *shape;
    GameWork *draw_state_p = &g_game_work;
    s32 depth_or_tag_mask;
    s32 y_span;
    s32 width_divisor;
    s32 point_index;
    ObjectNodeHeader *next;

    do {
        shape = shape_data;
        depth_or_tag_mask = 0;
        point_index = 4;
        for (; point_index >= 0; point_index--) {
            s32 point_depth;
            s32 biased_depth_sum;

            point_depth = RotTransPers(&shape->points[point_index], (s32 *)points[point_index],
                                   &half_width, &half_width);
            biased_depth_sum = depth_or_tag_mask - 8;
            depth_or_tag_mask = biased_depth_sum + point_depth;
        }

        y_span = (s16)points[0][1];
        y_span -= (s16)points[4][1];
        width_divisor = shape->width_divisor;
        y_span = abs(y_span);
        y_span = y_span / (width_divisor + 2);
        depth_or_tag_mask /= 5;
        half_width = y_span;

        if ((u32)depth_or_tag_mask < 0x1E0) {
            point_index = 0;
            do {
                GpuContext *draw_state = draw_state_p->draw_buffer;
                POLY_FT4 *primitive = draw_state->packetCursor;
                s32 next_index;
                u16 *current_point;
                u16 *next_point;
                u16 texture_attr;
                u16 start_x;
                u16 width_u16;
                u16 start_y;
                u16 end_y;
                u8 tex_coord;
                u8 right_u_or_top_v;
                u8 tex_span;

                draw_state->packetCursor = primitive + 1;
                /* BYTES: Copy the complete color word before setting the primitive header. */
                *(u32 *)&primitive->r0 = shape->color;
                SetPolyFT4(primitive);
                SetSemiTrans(primitive, 1);

                current_point = points[point_index];
                texture_attr = shape->tpage;
                next_index = point_index + 1;
                primitive->tpage = texture_attr;
                texture_attr = shape->clut;
                primitive->clut = texture_attr;

                start_x = current_point[0];
                width_u16 = half_width;
                next_point = points[next_index];
                primitive->x0 = start_x - width_u16;
                primitive->x1 = next_point[0] - width_u16;
                primitive->x2 = current_point[0] + width_u16;
                primitive->x3 = next_point[0] + width_u16;

                start_y = current_point[1];
                primitive->y0 = primitive->y2 = start_y;
                end_y = next_point[1];
                primitive->y1 = primitive->y3 = end_y;

                tex_coord = shape->u0;
                primitive->u0 = primitive->u2 = tex_coord;
                tex_span = shape->u_span;
                right_u_or_top_v = tex_coord + tex_span;
                primitive->u1 = primitive->u3 = right_u_or_top_v;

                right_u_or_top_v = shape->v0;
                primitive->v2 = primitive->v3 = right_u_or_top_v;
                tex_span = shape->v_span;
                primitive->v0 = primitive->v1 = (right_u_or_top_v + tex_span);

                addPrim(&draw_state_p->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE + depth_or_tag_mask], primitive);

                point_index = next_index;
            } while (point_index < 4);
        }
        next = NODE_HEADER(shape_data)->chain_next;
        if (next == 0) {
            break;
        }
        shape_data = NODE_BODY(next);
    } while (1);
    return 0;
}



/* Initializes, animates, and retires a jittering five-point effect. */
void animate_jittering_five_point_effect(JitteringFivePointEffect *effect)
{
    s32 point_index;
    s32 jitter_coord;
    s16 random_value;
    ObjectNodeHeader *entity_base;
    s32 update_value;

    effect->owner->flags |= 0x8000;
    switch (effect->state4A) {
    case 0:
        effect->timer48--;
        if ((s16)effect->timer48 > 0) {
            return;
        }
        entity_base = NODE_HEADER(effect);
        register_node(entity_base, project_linked_shape_quads);
        effect->value34 = 0x00C0C0C0;
        effect->tpage = GetTPage(0, 1, 0x2C0, 0x100);
        random_value = GetClut(0xA0, 0x1F7);
        point_index = 1;
        effect->clut = random_value;
        effect->tex_width = effect->tex_height = 0x1F;
        effect->tex_u = 0x80;
        effect->timer48 = 0;
        effect->tex_v = 0;
        effect->delta44 = -0x1C;
        do {
            effect->points[point_index].x = effect->points[0].x;
            effect->points[point_index].y = effect->points[0].y;
            effect->points[point_index].z = effect->points[0].z + effect->delta44 * point_index;
            point_index++;
        } while (point_index < 5);
        effect->state4A++;
        return;
    case 1:
        point_index = 1;
        if ((s16)effect->timer48 < 6) {
            do {
                jitter_coord = effect->points[0].x + rand() % 95 - 0x30;
                effect->points[point_index].x = jitter_coord;
                jitter_coord = effect->points[0].y + rand() % 95 - 0x30;
                effect->points[point_index].y = jitter_coord;
                point_index++;
            } while (point_index < 5);
            point_index = 1;
        } else {
            while (point_index < 5) {
                point_index++;
            }
        }
        for (point_index = 1; point_index < 5; point_index++) {
            effect->points[point_index].z = effect->points[0].z + effect->delta44 * point_index;
        }
        jitter_coord = effect->timer48;
        update_value = (u16)effect->delta44;
        jitter_coord++;
        effect->timer48 = jitter_coord;
        jitter_coord <<= 1;
        update_value -= jitter_coord;
        effect->delta44 = update_value;
        effect->tex_u = ((effect->timer48 & 3) << 5) + 0x80;
        effect->tex_v = ((s16)effect->timer48 >> 2) << 5;
        if ((s16)effect->timer48 >= 8) {
            effect->value34 = 0;
            effect->state4A++;
            return;
        }
        update_value = -0x101010;
        effect->value34 += update_value;
        return;
    case 2:
        NODE_MARK_REMOVE(effect);
        return;
    }
}




/* Fades the object's packed color to zero, then sets completion flags. */
void fade_packed_object_color_to_zero(JitteringFivePointEffect *object) {
    s16 fade_state;
    FadingProjectileSpellBody *linked_object;

    linked_object = object->owner;
    linked_object->flags |= 0x8000;
    object->clut =
        GetClut((rand() & 0xF) * 0x10, 0x1F8);
    fade_state = object->state4A;
    switch (fade_state) {
    case 0:
        if ((u8)object->value34 < 0x31U) {
            object->value34 = 0;
            object->state4A++;
            return;
        }
        object->value34 -= 0x303030;
        break;
    case 1:
        NODE_MARK_REMOVE(object);
        break;
    }
}

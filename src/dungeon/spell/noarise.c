#include "dungeon/effect/particle.h"
#include "dungeon/effect/rotating_quad.h"
#include "dungeon/effect/screen.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "sdk/libc.h"
#include "sdk/libgpu.h"
#include "shared/object_node_flags.h"
#include "shared/audio_commands.h"
/* Staged target effects, moving sprite fades, linked quad rendering, and five-point animation. */
#include "shared/object_flags.h"
#include "dungeon/spell/noarise.h"
#include "shared/entity.h"
#include "dungeon/effect/sprite/unaligned_direction_steps.h"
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
#include "shared/actor_property_flags.h"
#include "shared/slus_callbacks.h"
#include "dungeon/effect.h"

enum {
    NOARISE_JITTER_WAIT_INIT = 0,
    NOARISE_JITTER_ANIMATE = 1,
    NOARISE_JITTER_REMOVE = 2
};
#define NOARISE_COLUMN_MASK 3
#define NOARISE_FADE_CLUT_MASK 0xF

/* The module's entry pointer, the first word of its read-only data. The state table of the switch below
 * follows it, and then the code. */
void (*const noarise_entry)(FadingProjectileSpellBody *, ObjectPosition *) = update_noarise_spell;

/* spell.phase of the spell. */
enum FadingSpriteSpellPhase {
    FADING_SPRITE_SPELL_WAIT_RELEASE = 0, /* wait until the caster lets the spell go, then aim */
    FADING_SPRITE_SPELL_FLY = 1, /* fly for eight ticks */
    FADING_SPRITE_SPELL_ARRIVE = 2, /* wait ten ticks, then create the jittering parts; without a target go to the end */
    FADING_SPRITE_SPELL_HIT = 3, /* create quads in the last ticks of the wait, then do the damage */
    FADING_SPRITE_SPELL_SCATTER = 4, /* for ten ticks add one larger particle a tick to the swarm */
    FADING_SPRITE_SPELL_WAIT_PARTS = 5, /* wait until no part is left, then remove */
};

/* Values of EffectRecord.state. */
enum NoariseMoteState {
    NOARISE_MOTE_WAIT = 0, /* The mote moves already but is not drawn during its random delay */
    NOARISE_MOTE_FADE = 1, /* The mote stays in place while it is animated and grows darker */
};

/* Runs a wind spell: a swarm of particles flies from the caster to the target tile, then hits the target, if any,
 * with wind. */
void update_noarise_spell(FadingProjectileSpellBody *action, ObjectPosition *motion_arg) {
    ActorRecord *caster;
    SpriteFrameState *caster_sprite;
    ObjectNodeHeader *caster_node;
    ObjectNodeHeader *effect;
    SpriteFrameState *sprite;
    JitteringFivePointEffect *body;
    EffectRecord *particle_data;
    SpriteFrameState *attachment_sprite;
    SVECTOR coord_offset;
    s32 state;
    s32 index;
    u16 launch_x;
    u16 launch_y;
    s16 launch_floor_z;
    s32 height_limit;
    caster = action->spell.caster;
    state = action->spell.phase;
    caster_sprite = NODE_HEADER(caster)->sprite;
    caster_node = NODE_HEADER(caster);

    if (state != FADING_SPRITE_SPELL_WAIT_RELEASE && state != FADING_SPRITE_SPELL_WAIT_PARTS) {
        s32 start_timer;
        u16 sprite_flags;

        for (index = 7; index >= 0; index--) {
            ObjectNodeHeader *particle = alloc_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE,
                                                         &scene_object_list_anchor.next);

            if (particle != NULL) {
                AnimationFrameEntry *frame;

                particle_data = NODE_BODY(particle);
                sprite = particle->sprite;
                particle->update_callback = update_motion_and_fade_sprite;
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
                sprite_flags = sprite->flags;
                sprite->scale_y = ONE / 2;
                sprite->scale_x = ONE / 2;
                sprite_flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                sprite->flags = sprite_flags;
                if (index & 1) {
                    sprite->tpage_abr = BLEND_ADD;
                    sprite->color.word = 0x00404040;
                    sprite->frame_entry = shared_sprite_entries;
                    particle_data->fade_step = 16;
                } else {
                    sprite->tpage_abr = BLEND_ADD_QUARTER;
                    sprite->frame_entry = rotating_particle_sprite_entries;
                    sprite->color.word = 0x00282828;
                    particle_data->fade_step = 8;
                }

                frame = sprite->frame_entry;
                sprite->source = frame->source.commands;
                sprite->frame_index = 0;
                sprite->frame_ticks = 0;
                particle_data->owner = action;
                start_timer = rand() & 3;
                particle_data->timer = start_timer;
                particle_data->state = NOARISE_MOTE_WAIT;
            }
        }
        state = action->spell.phase;
    }
    switch (state) {
    case FADING_SPRITE_SPELL_WAIT_RELEASE:
        if ((action->spell.context[0] & ACTION_SPELL_RELEASED) == 0) {
            return;
        }
        if (caster->creature.target == NULL) {
            caster->creature.target_tile_x = caster_sprite->tile_x;
            caster->creature.target_tile_y = caster_sprite->tile_y;
        } else {
            sprite = NODE_HEADER(caster->creature.target)->sprite;
            caster->creature.target_tile_x = sprite->tile_x;
            caster->creature.target_tile_y = sprite->tile_y;
        }
        attachment_sprite = caster_node->sprite;
        if (get_sprite_attachment_offset(attachment_sprite->source, attachment_sprite, &coord_offset, 0) == NULL) {
            coord_offset.vx = coord_offset.vy = coord_offset.vz = 0;
        }
        motion_arg->x.w.i = caster_node->position->x.w.i +
                            coord_offset.vx;
        motion_arg->y.w.i = caster_node->position->y.w.i +
                            coord_offset.vy;
        motion_arg->z.w.i = caster_node->position->z.w.i +
                            coord_offset.vz;
        action->wait_ticks = 8;

        launch_x = motion_arg->x.w.i;
        motion_arg->velocity_x.w.i = distance_to_tile_center(caster->creature.target_tile_x, launch_x);
        motion_arg->velocity_x.v /= action->wait_ticks;

        launch_y = motion_arg->y.w.i;
        motion_arg->velocity_y.w.i = distance_to_tile_center(caster->creature.target_tile_y, launch_y);
        motion_arg->velocity_y.v /= action->wait_ticks;
        height_limit = (s16)(caster_node->position->z.w.i - 48);
        launch_floor_z = sample_terrain_surface_height(motion_arg->x.w.i, motion_arg->y.w.i, height_limit);
        motion_arg->velocity_z.w.i = launch_floor_z - motion_arg->z.w.i;
        motion_arg->velocity_z.v /= action->wait_ticks;
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        action->spell.phase++;
        return;

    case FADING_SPRITE_SPELL_FLY:
        motion_arg->x.v += motion_arg->velocity_x.v;
        motion_arg->y.v += motion_arg->velocity_y.v;
        motion_arg->z.v += motion_arg->velocity_z.v;
        if (--action->wait_ticks > 0) {
            return;
        }
        action->wait_ticks = 10;
        action->spell.phase++;
        return;

    case FADING_SPRITE_SPELL_ARRIVE:
        action->wait_ticks--;
        if (action->wait_ticks > 0) {
            return;
        }
        if (caster->creature.target == NULL) {
            action->spell.phase = FADING_SPRITE_SPELL_WAIT_PARTS;
            return;
        }

        for (index = 8; index >= 0; index -= 4) {
            effect = alloc_list_node(NODE_PLAIN_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
            if (effect != NULL) {
                body = NODE_BODY(effect);
                effect->update_callback = animate_jittering_five_point_effect;
                body->delay_or_frame = index;
                body->points[0].x = motion_arg->x.w.i;
                body->points[0].y = motion_arg->y.w.i;
                body->points[0].z = motion_arg->z.w.i;
                body->width_divisor = 3;
                body->owner = action;
                body->strip_phase = NOARISE_JITTER_WAIT_INIT;
            }
        }
        action->wait_ticks = 8;
        action->spell.phase++;
        return;

    case FADING_SPRITE_SPELL_HIT:
        if (action->wait_ticks < 6) {
            effect = alloc_list_node(NODE_PLAIN_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
            if (effect != NULL) {
                body = NODE_BODY(effect);
                effect->update_callback = fade_packed_object_color_to_zero;
                register_node(effect, project_linked_shape_quads);
                body->points[0].x =
                    motion_arg->x.w.i + (rand() & 0x3F) - 32;
                body->points[0].y =
                    motion_arg->y.w.i + (rand() & 0x3F) - 32;
                body->points[0].z = motion_arg->z.w.i;
                body->tpage = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD_QUARTER, PARTICLE_PAGE_X, PARTICLE_PAGE_Y);
                body->color.word = 0x00707070;
                if (action->wait_ticks & 1) {
                    body->tex_u = 160;
                    body->tex_v = 0;
                } else {
                    body->tex_u = EFFECT_STRIP_U_ORIGIN;
                    body->tex_v = 32;
                }
                body->tex_width = 191;
                body->tex_height = EFFECT_STRIP_CELL_SPAN;
                body->clut = GetClut(EFFECT_STRIP_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
                body->width_divisor = 6;
                for (index = 1; index < NOARISE_POINT_COUNT; index++) {
                    body->points[index].x = body->points[index - 1].x + rand() % 159 - 80;
                    body->points[index].y = body->points[index - 1].y + rand() % 159 - 80;
                    body->points[index].z = body->points[index - 1].z - ((rand() & 0x1F) + 20);
                }
                body->owner = action;
                body->strip_phase = 0;
            }
        }
        action->wait_ticks--;
        if (action->wait_ticks > 0) {
            return;
        }
        if (caster->creature.target != NULL) {
            apply_attack_power_and_element_effects(caster->creature.target, 10,
                                                   action->spell.variant, ACTOR_ELEMENT_WIND,
                                                   caster->creature.facing, caster, 2);
        }
        action->wait_ticks = 10;
        action->spell.phase++;
        return;

    case FADING_SPRITE_SPELL_SCATTER:
        effect = alloc_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
        if (effect != NULL) {
            AnimationFrameEntry *frame;

            particle_data = NODE_BODY(effect);
            sprite = effect->sprite;
            effect->update_callback = update_motion_and_fade_sprite;
            effect->position->x.v =
                motion_arg->x.v +
                (((rand() & 0x1FF) - 255) << 13);
            effect->position->y.v =
                motion_arg->y.v +
                (((rand() & 0x1FF) - 255) << 13);
            effect->position->z.v =
                motion_arg->z.v -
                ((rand() & 0x1FF) << 12) + 0xFFE00000;
            sprite->scale_y = ONE * 3 / 4;
            sprite->scale_x = ONE * 3 / 4;
            sprite->tpage_abr = BLEND_ADD;
            sprite->frame_entry = moving_sprite_entries;
            sprite->color.word = COLOR_NEUTRAL;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            particle_data->fade_step = 8;

            frame = sprite->frame_entry;
            sprite->source = frame->source.commands;
            sprite->frame_index = 0;
            sprite->frame_ticks = 0;
            particle_data->owner = action;
            particle_data->timer = rand() & 3;
            particle_data->state = NOARISE_MOTE_WAIT;
        }
        action->wait_ticks--;
        if (action->wait_ticks > 0) {
            return;
        }
        action->spell.phase++;
        return;

    case FADING_SPRITE_SPELL_WAIT_PARTS: {
        s16 flags = action->flags;

        if (flags & SPELL_PART_ALIVE) {
            action->flags &= ~SPELL_PART_ALIVE;
            return;
        }
        g_dungeon_status.active_actor = NULL;
        NODE_MARK_REMOVE(action);
    }
    }
}

/* Updates the effect's motion, waits for its timer, then fades its sprite to
 * black and marks the effect (header and global flags) finished. */
void update_motion_and_fade_sprite(EffectRecord *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    FadingProjectileSpellBody *owner = effect->owner;
    s32 z_velocity;
    u8 brightness;

    owner->flags |= SPELL_PART_ALIVE;

    z_velocity = position->velocity_z.v;
    if (z_velocity != 0) {
        z_velocity -= 0x20000;
    }
    position->velocity_z.v = z_velocity;
    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;
    position->z.v += position->velocity_z.v;

    switch (effect->state) {
    case NOARISE_MOTE_WAIT:
        effect->timer--;
        if (effect->timer <= 0) {
            register_node(NODE_HEADER(effect), project_sprite_chain);
            effect->state += 1;
        }
        break;

    case NOARISE_MOTE_FADE:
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
s32 project_linked_shape_quads(FivePointProjectionBody *shape_data, ObjectPosition *unused_position,
                               SpriteFrameState *unused_sprite) {
    PackedScreenPoint points[NOARISE_POINT_COUNT];
    s32 half_width;
    FivePointProjectionBody *shape;
    GameWork *work = &g_game_work;
    s32 depth;
    s32 point_index;
    ObjectNodeHeader *next;

    for (;;) {
        shape = shape_data;
        depth = 0;
        for (point_index = 4; point_index >= 0; point_index--) {
            depth += RotTransPers(&shape->points[point_index], &points[point_index].word, &half_width, &half_width) - 8;
        }

        half_width = abs(points[0].parts.y - points[4].parts.y) / (shape->width_divisor + 2);
        depth /= NOARISE_POINT_COUNT;

        if ((u32)depth < GPU_ORDER_DEPTH_COUNT) {
            for (point_index = 0; point_index < NOARISE_QUAD_COUNT; point_index++) {
                GpuContext *draw_state = work->draw_buffer;
                POLY_FT4 *primitive = draw_state->packetCursor;
                u8 u, v;

                draw_state->packetCursor = primitive + 1;
                primitive->color = shape->color;
                SetPolyFT4(primitive);
                SetSemiTrans(primitive, GPU_SEMITRANS_ON);

                primitive->tpage = shape->tpage;
                primitive->clut = shape->clut;

                primitive->x0 = points[point_index].parts.x - half_width;
                primitive->x1 = points[point_index + 1].parts.x - half_width;
                primitive->x2 = points[point_index].parts.x + half_width;
                primitive->x3 = points[point_index + 1].parts.x + half_width;

                primitive->y0 = primitive->y2 = points[point_index].parts.y;
                primitive->y1 = primitive->y3 = points[point_index + 1].parts.y;

                u = shape->u0;
                primitive->u0 = primitive->u2 = u;
                primitive->u1 = primitive->u3 = u + shape->u_span;
                v = shape->v0;
                primitive->v2 = primitive->v3 = v;
                primitive->v0 = primitive->v1 = v + shape->v_span;

                addPrim(&work->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE + depth], primitive);
            }
        }
        next = NODE_HEADER(shape_data)->chain_next;
        if (next == NULL) {
            break;
        }
        shape_data = NODE_BODY(next);
    }
    return 0;
}

/* Initializes, animates, and retires a jittering five-point effect. */
void animate_jittering_five_point_effect(JitteringFivePointEffect *effect) {
    s32 point_index;
    s32 jitter_coord;
    s16 clut;
    ObjectNodeHeader *entity_base;
    s32 z_step;

    effect->owner->flags |= SPELL_PART_ALIVE;
    switch (effect->strip_phase) {
    case NOARISE_JITTER_WAIT_INIT:
        effect->delay_or_frame--;
        if ((s16)effect->delay_or_frame > 0) {
            return;
        }
        entity_base = NODE_HEADER(effect);
        register_node(entity_base, project_linked_shape_quads);
        effect->color.word = COLOR_BRIGHT_GRAY;
        effect->tpage = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, PARTICLE_PAGE_X, PARTICLE_PAGE_Y);
        clut = GetClut(EFFECT_STRIP_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
        point_index = 1;
        effect->clut = clut;
        effect->tex_width = effect->tex_height = EFFECT_STRIP_CELL_SPAN;
        effect->tex_u = EFFECT_STRIP_U_ORIGIN;
        effect->delay_or_frame = 0;
        effect->tex_v = 0;
        effect->z_step = -0x1C;
        do {
            effect->points[point_index].x = effect->points[0].x;
            effect->points[point_index].y = effect->points[0].y;
            effect->points[point_index].z = effect->points[0].z + effect->z_step * point_index;
            point_index++;
        } while (point_index < NOARISE_POINT_COUNT);
        effect->strip_phase++;
        return;
    case NOARISE_JITTER_ANIMATE:
        point_index = 1;
        if ((s16)effect->delay_or_frame < 6) {
            do {
                jitter_coord = effect->points[0].x + rand() % 95 - 0x30;
                effect->points[point_index].x = jitter_coord;
                jitter_coord = effect->points[0].y + rand() % 95 - 0x30;
                effect->points[point_index].y = jitter_coord;
                point_index++;
            } while (point_index < NOARISE_POINT_COUNT);
            point_index = 1;
        } else {
            while (point_index < NOARISE_POINT_COUNT) {
                point_index++;
            }
        }
        for (point_index = 1; point_index < NOARISE_POINT_COUNT; point_index++) {
            effect->points[point_index].z = effect->points[0].z + effect->z_step * point_index;
        }
        jitter_coord = effect->delay_or_frame;
        z_step = (u16)effect->z_step;
        jitter_coord++;
        effect->delay_or_frame = jitter_coord;
        jitter_coord <<= 1;
        z_step -= jitter_coord;
        effect->z_step = z_step;
        effect->tex_u = ((effect->delay_or_frame & NOARISE_COLUMN_MASK) << 5) + EFFECT_STRIP_U_ORIGIN;
        effect->tex_v = ((s16)effect->delay_or_frame >> 2) << 5;
        if ((s16)effect->delay_or_frame >= 8) {
            effect->color.word = 0;
            effect->strip_phase++;
            return;
        }
        effect->color.word -= 0x101010;
        return;
    case NOARISE_JITTER_REMOVE:
        NODE_MARK_REMOVE(effect);
        return;
    }
}

/* Fades the object's packed color to zero, then sets completion flags. */
void fade_packed_object_color_to_zero(JitteringFivePointEffect *object) {
    s16 fade_state;
    FadingProjectileSpellBody *owner;

    owner = object->owner;
    owner->flags |= SPELL_PART_ALIVE;
    object->clut =
        GetClut((rand() & NOARISE_FADE_CLUT_MASK) * 0x10, EFFECT_PALETTE_ROW_Y);
    fade_state = object->strip_phase;
    switch (fade_state) {
    case 0:
        if (object->color.c.r < 0x31U) {
            object->color.word = 0;
            object->strip_phase++;
            return;
        }
        object->color.word -= 0x303030;
        break;
    case 1:
        NODE_MARK_REMOVE(object);
        break;
    }
}

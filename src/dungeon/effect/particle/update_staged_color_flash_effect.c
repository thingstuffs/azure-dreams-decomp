#include "shared/gpu_packets.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "shared/audio_commands.h"
/* Staged target motion, layered sprite-chain drawing, and delayed sprite fading. */
#include "shared/object_node.h"
#include "dungeon/effect/particle/update_staged_color_flash_effect.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect/particle.h"
#include "dungeon/item.h"
#include "dungeon/system.h"

#include "shared/dungeon_sprite_data.h"
#include "shared/game_work.h"
#include "shared/actor_property_flags.h"
#include "dungeon/actor/ability_eligibility.h"
#include "shared/spell_ids.h"
/* The module's entry pointer. The state table of its switch comes after it. */
void (*const dungeon_1864800_entry)(FadingProjectileSpellBody *, ObjectPosition *, SpriteFrameState *) = update_noabrid_spell;

/*
 * Returns the signed 16-bit difference between the target grid coordinate scaled by 64 and the
 * start adjusted by 32.
 */
static __inline__ s16 get_axis_delta_to_tile_center(s8 target_coord, u16 start) {
    s32 t = target_coord;
    t <<= TILE_SHIFT;
    start -= TILE_SIZE / 2;
    return t - start;
}

/* spell.phase of the spell. */
enum ColorFlashSpellPhase {
    COLOR_FLASH_SPELL_WAIT_RELEASE = 0, /* wait until the caster lets the spell go, then aim; with the spell and its target off screen do the damage at once and go to WAIT_PARTS */
    COLOR_FLASH_SPELL_FLY = 1, /* fly for eight ticks */
    COLOR_FLASH_SPELL_ARRIVE = 2, /* wait twelve ticks; without a target, go to the end */
    COLOR_FLASH_SPELL_HIT = 3, /* flash and throw particles for ten ticks, do the damage when seven are left */
    COLOR_FLASH_SPELL_HOLD = 4, /* wait eight ticks */
    COLOR_FLASH_SPELL_WAIT_PARTS = 5, /* wait until no part is left, then remove */
};

/* Updates a staged effect, moves it toward its target, and emits particles. */
void update_noabrid_spell(FadingProjectileSpellBody *effect, ObjectPosition *motion, SpriteFrameState *source_render) {
    ActorRecord *owner;
    SVECTOR delta;
    s32 target_timer;
    ObjectNodeHeader *owner_start;
    SpriteFrameState *owner_sprite;
    ObjectNodeHeader *spawned;
    FadingProjectileEffectBody *particle_data;
    SpriteFrameState *sprite;
    s32 particles_left;
    SpriteSourceEntry *sprite_page;
    s16 state;
    u16 timer_reset;

    owner = effect->spell.caster;
    owner_start = NODE_HEADER(owner);
    state = effect->spell.phase;
    owner_sprite = NODE_HEADER(owner)->sprite;
    if (state != COLOR_FLASH_SPELL_WAIT_RELEASE) {
        if (state < COLOR_FLASH_SPELL_WAIT_PARTS) {
            particles_left = 12;
            sprite_page = &secondary_sprite;
            while (particles_left >= 0) {
                spawned = allocate_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
                if (spawned != 0) {
                    void *texture_page;
                    u16 flags;

                    particle_data = NODE_BODY(spawned);
                    sprite = spawned->sprite;
                    spawned->update_callback = fade_effect_sprite_to_black;
                    spawned->position->x.v =
                        motion->x.v + (((rand() & 0x1FF) - 255) << 13);
                    spawned->position->y.v =
                        motion->y.v + (((rand() & 0x1FF) - 255) << 13);
                    spawned->position->z.v =
                        motion->z.v + (((rand() & 0x1FF) - 255) << 10);

                    flags = sprite->flags;
                    sprite->scale_x = sprite->scale_y = ONE;
                    sprite->tpage_abr = BLEND_SUBTRACT;
                    sprite->frame_entry = sprite_page;
                    sprite->flags = flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
                    texture_page = sprite_page->source;
                    sprite->frame_index = 0;
                    sprite->frame_ticks = 0;
                    sprite->color.word = 0x00404040;
                    sprite->source = texture_page;
                    particle_data->owner = effect;
                    particle_data->timer = rand() & 3;
                    particle_data->brightness_step = 8;
                    particle_data->state = 0;
                }
                particles_left--;
            }
        }
    }
    switch (effect->spell.phase) {
    case COLOR_FLASH_SPELL_WAIT_RELEASE:
    {
        s32 target_x;
        ActorRecord *target;
        if ((*effect->spell.context & ACTION_SPELL_RELEASED) == 0) {
            return;
        }
        target = scan_actor_along_heading(
            owner,
            owner_sprite->tile_x,
            owner_sprite->tile_y,
            owner->creature.facing,
            get_spell_range(SPELL_NOABRID));
        owner->creature.target = target;
        if (target == 0) {
            owner->creature.target_tile_x = owner_sprite->tile_x;
            owner->creature.target_tile_y = owner_sprite->tile_y;
        } else {
            sprite = NODE_HEADER(target)->sprite;
            if ((sprite->flags & SPRITE_OFFSCREEN) != 0) {
                if ((source_render->flags & SPRITE_OFFSCREEN) != 0) {
                    apply_attack_power_and_element_effects(
                        owner->creature.target,
                        10,
                        effect->spell.variant,
                        ACTOR_ELEMENT_WIND,
                        owner->creature.facing,
                        owner,
                        2);
                    effect->spell.phase = COLOR_FLASH_SPELL_WAIT_PARTS;
                    return;
                }
            }
            owner->creature.target_tile_x = sprite->tile_x;
            owner->creature.target_tile_y = sprite->tile_y;
        }
        if (get_sprite_attachment_offset(
            owner_start->sprite->source,
            owner_start->sprite, &delta, 0) == 0) {
            delta.vx = delta.vy = delta.vz = 0;
        }
        motion->x.w.i =
            owner_start->position->x.w.i + delta.vx;
        motion->y.w.i =
            owner_start->position->y.w.i + delta.vy;
        motion->z.w.i =
            owner_start->position->z.w.i + delta.vz;
        effect->wait_ticks = 8;
        target_x = owner->creature.target_tile_x;
        motion->velocity_x.w.i =
            get_axis_delta_to_tile_center(target_x, motion->x.w.i);
        motion->velocity_x.v /= effect->wait_ticks;
        target_x = owner->creature.target_tile_y;
        motion->velocity_y.w.i =
            get_axis_delta_to_tile_center(target_x, motion->y.w.i);
        motion->velocity_y.v /= effect->wait_ticks;
        motion->velocity_z.w.i = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
            owner_start->position->z.w.i - 48) -
            ((u16)motion->z.w.i + 176);
        motion->velocity_z.v /= effect->wait_ticks;
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        effect->spell.phase++;
        return;
    }

    case COLOR_FLASH_SPELL_FLY:
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        effect->wait_ticks--;
        if (effect->wait_ticks > 0) {
            return;
        }
        target_timer = 12;
        effect->wait_ticks = target_timer; effect->spell.phase++;
        return;

    case COLOR_FLASH_SPELL_ARRIVE:
    {
        effect->wait_ticks--;
        if (effect->wait_ticks > 0) {
            return;
        }
        if (owner->creature.target == 0) {
            effect->wait_ticks = 8;
            effect->spell.phase = COLOR_FLASH_SPELL_WAIT_PARTS;
            return;
        }
        target_timer = 10;
        effect->wait_ticks = target_timer; effect->spell.phase++;
        return;
    }

    case COLOR_FLASH_SPELL_HIT:
        if ((effect->flags & ~SPELL_PART_ALIVE) == 0) {
            spawned = allocate_list_node(NODE_PLAIN_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
            if (spawned != 0) {
                StagedColorFlashBody *burst_data = NODE_BODY(spawned);
                spawned->update_callback = update_staged_color_flash_effect;
                register_node(spawned, draw_layered_vertical_sprite_chain);
                burst_data->ticks = 8;
                burst_data->owner = effect;
                burst_data->position.vx = motion->x.w.i;
                burst_data->position.vy = motion->y.w.i;
                burst_data->position.vz = motion->z.w.i;
                effect->flags++;
                burst_data->phase = 0;
            }
        }
        if (effect->wait_ticks == 7 &&
            owner->creature.target != 0) {
            apply_attack_power_and_element_effects(
                owner->creature.target,
                10,
                effect->spell.variant,
                ACTOR_ELEMENT_WIND,
                owner->creature.facing,
                owner,
                2);
        }
        for (particles_left = 20; particles_left >= 0; particles_left--) {
            spawned = allocate_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
            if (spawned != 0) {
                void *texture_page;
                u16 flags;

                particle_data = NODE_BODY(spawned);
                sprite = spawned->sprite;
                spawned->update_callback = fade_effect_sprite_to_black;
                spawned->position->x.v =
                    motion->x.v;
                spawned->position->y.v =
                    motion->y.v;
                state = (rand() & 0x3F) - 176;
                spawned->position->z.w.i =
                    motion->z.w.i - state;
                spawned->position->velocity_x.w.i = (rand() & 0xF) - 8;
                spawned->position->velocity_y.w.i = (rand() & 0xF) - 8;
                spawned->position->velocity_z.w.i = -(rand() & 7);
                flags = sprite->flags;
                sprite->scale_x = sprite->scale_y = ONE;
                sprite->tpage_abr = BLEND_ADD_QUARTER;
                sprite->frame_entry = fading_sprite_entries;
                sprite->flags = flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
                texture_page = fading_sprite_entries->source;
                sprite->frame_index = 0;
                sprite->frame_ticks = 0;
                sprite->color.word = 0x00404040;
                sprite->source = texture_page;
                particle_data->owner = effect;
                particle_data->timer = rand() & 3;
                particle_data->brightness_step = 16;
                particle_data->state = 0;
            }
        }
        effect->wait_ticks--;
        if (effect->wait_ticks > 0) {
            return;
        }
        timer_reset = 8;
        effect->wait_ticks = timer_reset; effect->spell.phase++;
        return;

    case COLOR_FLASH_SPELL_HOLD:
        effect->wait_ticks--;
        if (effect->wait_ticks > 0) {
            return;
        }
        effect->spell.phase++;
        return;

    case COLOR_FLASH_SPELL_WAIT_PARTS:
        if (((s16)effect->flags & SPELL_PART_ALIVE) != 0) {
            effect->flags &= ~SPELL_PART_ALIVE;
            return;
        }
        g_dungeon_status.active_actor = 0;
        NODE_MARK_REMOVE(effect);

        return;
    }
}

/*
 * Advances the two position halfwords, sets successive color words to 0x00808080, then subtracts
 * 0x00202020 from all five. After the color countdown and a three-count delay, marks the effect
 * and global object flags for removal.
 */
void update_staged_color_flash_effect(StagedColorFlashBody *effect) {
    s32 i;
    s32 elapsed;

    effect->owner->flags |= SPELL_PART_ALIVE;
    effect->position.vx += effect->step_x;
    effect->position.vy += effect->step_y;
    effect->ticks--;
    switch (effect->phase) {
    case 0:
        elapsed = 7 - effect->ticks;
        if (elapsed < 5) {
            effect->colors[elapsed] = COLOR_NEUTRAL;
        } else {
            for (i = 4; i >= 0; i--) {
                effect->colors[i] -= 0x202020;
            }
        }
        if (effect->ticks > 0) {
            return;
        }
        effect->ticks = 3;
        effect->phase++;
        return;
    case 1:
        if (effect->ticks > 0) {
            return;
        }
        effect->phase++;
        return;
    case 2:
        NODE_MARK_REMOVE(effect);
    }
}


/* Draw textured quads with randomized texture and horizontal jitter for each linked effect node. */
s32 draw_layered_vertical_sprite_chain(StagedColorFlashBody *node, ObjectPosition *unused_position, SpriteFrameState *unused_sprite)
{
    GameWork *work = &g_game_work;
    u32 u_choices[2] = {0xA0, 0x80};
    u32 v_choices[2] = {0, 0x20};
    SVECTOR world_pos;
    SignedPair16 points[2];
    s32 scratch;
    POLY_FT4 *prim;
    POLY_GT4 *reservation;
    ObjectNodeHeader *next;
    StagedColorFlashBody *effect;
    s32 height;
    s32 u;
    s32 v;
    s32 depth;
    s32 i;

    for (;;) {
        u16 glow_x;
        u16 glow_half_width;

        effect = node;
        world_pos = effect->position;
        for (i = 0; i < 2; i++) {
            depth = RotTransPers(&world_pos, (s32 *)&points[i], &scratch, &scratch) - 8;
            world_pos.vz += 0xB0;
        }
        height = points[0].y - points[1].y;

        if ((u32)depth < GPU_ORDER_DEPTH_COUNT) {
            u16 x;
            u16 half_width;
            u8 frame;

            prim = work->draw_buffer->packetCursor;
            reservation = work->draw_buffer->packetCursor;
            work->draw_buffer->packetCursor = reservation + 1;
            *(u32 *)&prim->r0 = COLOR_NEUTRAL;
            SetPolyFT4(prim);
            SetSemiTrans(prim, 1);
            prim->tpage = GetTPage(TEXTURE_4BIT, BLEND_RATE_HALF, 0x2C0, 0x100);
            prim->clut = GetClut(0xA0, 0x1F7);
            scratch = height / 6;
            x = points[0].x;
            half_width = scratch;
            prim->x0 = prim->x1 = x + half_width;
            prim->x2 = prim->x3 = points[0].x - half_width;
            prim->y0 = prim->y2 = points[0].y;
            prim->y1 = prim->y3 = points[1].y;
            scratch = 7 - effect->ticks;
            frame = scratch;
            u = (frame & 3) << 5;
            prim->u0 = prim->u2 = u - 0x80;
            prim->u1 = prim->u3 = u - 0x61;
            v = scratch >> 2 << 5;
            prim->v2 = prim->v3 = v;
            prim->v0 = prim->v1 = v + 0x1F;
            addPrim(&work->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE + depth], prim);
        }

        prim = work->draw_buffer->packetCursor;
        reservation = work->draw_buffer->packetCursor;
        work->draw_buffer->packetCursor = reservation + 1;
        *(u32 *)&prim->r0 = 0x00161616;
        SetPolyFT4(prim);
        SetSemiTrans(prim, 1);
        prim->tpage = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD_QUARTER, 0x2C0, 0x100);
        prim->clut = GetClut((rand() & 0xF) << 4, 0x1F8);
        i = rand() & 1;
        prim->u0 = prim->u2 = u_choices[i];
        prim->u1 = prim->u3 = u_choices[i] + 0x5F;
        prim->v0 = prim->v1 = v_choices[i] + 0x20;
        prim->v2 = prim->v3 = v_choices[i];
        i = rand() % 64 - 0x20;
        i = (i >> 1) + (i >> 2);
        scratch = height / 6;
        glow_x = points[0].x;
        glow_half_width = scratch;
        prim->x0 = prim->x1 = glow_x + glow_half_width + i;
        prim->x2 = prim->x3 = points[0].x - glow_half_width + i * 2;
        prim->y0 = prim->y2 = points[0].y;
        prim->y1 = prim->y3 = points[1].y;
        addPrim(&work->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE + depth], prim);

        next = NODE_HEADER(node)->chain_next;
        if (next == 0) {
            break;
        }
        node = NODE_BODY(next);
    }
    return 0;
}

/* Updates effect motion, waits for its timer, then fades its sprite to black. */
void fade_effect_sprite_to_black(FadingProjectileEffectBody *effect, ObjectPosition *motion, SpriteFrameState *sprite) {
    FadingProjectileSpellBody *owner = effect->owner;
    s32 z_velocity;

    owner->flags |= SPELL_PART_ALIVE;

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
            effect->state++;
        }
        break;

    case 1:
        advance_sprite_animation_and_textures(sprite);
        if (sprite->flags & SPRITE_ANIM_DONE) {
            sprite->frame_index = 0;
            sprite->frame_ticks = 0;
        }
        if (sprite->color.c.r <= effect->brightness_step) {
            sprite->color.word = 0;
            NODE_MARK_REMOVE(effect);
            return;
        }
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = (sprite->color.c.b - effect->brightness_step);
        break;
    }
}

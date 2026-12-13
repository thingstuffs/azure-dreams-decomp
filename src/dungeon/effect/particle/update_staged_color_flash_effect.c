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

#include "shared/dungeon_effect_state.h"
#include "shared/dungeon_sprite_data.h"
/* Normal selector 9: ordinary typed entry pointer; gcc emits the state table. */
void (*const dungeon_1864800_entry)(FadingProjectileSpellBody *, ObjectPosition *, SpriteFrameState *) = run_fading_target_projectile;

/*
 * Returns the signed 16-bit difference between the target grid coordinate scaled by 64 and the
 * start adjusted by 32.
 */
static __inline__ s16 delta_axis(s8 target, u16 start) {
    s32 t = target;
    t <<= 6;
    start -= 32;
    return t - start;
}

/* Updates a staged effect, moves it toward its target, and emits particles. */
void run_fading_target_projectile(FadingProjectileSpellBody *effect, ObjectPosition *motion, SpriteFrameState *source_render) {
    ActorRecord *owner;
    Vec3 delta;
    s32 target_timer;
    ObjectNodeHeader *owner_start;
    SpriteFrameState *owner_sprite;
    ObjectNodeHeader *spawned;
    FadingProjectileEffectBody *particle_data;
    SpriteFrameState *sprite;
    s32 particles_left;
    SpriteSourceEntry *sprite_page;
    s16 state;
    s16 state_2;

    owner = effect->spell.caster;
    {
        owner_start = NODE_HEADER(owner);
    }
    state = effect->spell.phase;
    owner_sprite = NODE_HEADER(owner)->sprite;
    if (state != 0) {
        if (state < 5) {
            particles_left = 12;
            sprite_page = &secondary_sprite;
            do {
                spawned = allocate_list_node(0x312, &scene_object_list_anchor.next);
                if (spawned != 0) {
                    particle_data = NODE_BODY(spawned);
                    sprite = spawned->sprite;
                    spawned->update_callback = fade_effect_sprite_to_black;
                    spawned->position->x.v =
                        motion->x.v + (((rand() & 0x1FF) - 255) << 13);
                    spawned->position->y.v =
                        motion->y.v + (((rand() & 0x1FF) - 255) << 13);
                    spawned->position->z.v =
                        motion->z.v + (((rand() & 0x1FF) - 255) << 10);

                    {
                        u16 flags = sprite->flags;
                        sprite->scale_y = 0x1000;
                        sprite->scale_x = 0x1000;
                        sprite->tpage_abr = 0x40;
                        sprite->frame_entry = sprite_page;
                        sprite->flags = flags | 0xC;
                        {
                            void *texture_page = sprite_page->source;
                            sprite->frame_index = 0;
                            sprite->frame_ticks = 0;
                            sprite->color.word = 0x00404040;
                            sprite->source = texture_page;
                        }
                    }
                    particle_data->owner = effect;
                    particle_data->timer = rand() & 3;
                    particle_data->brightness_step = 8;
                    particle_data->state = 0;
                }
                particles_left--;
            } while (particles_left >= 0);
        }
    }
    switch (effect->spell.phase) {
    case 0:
    {
        ActorRecord *target;
        if ((*effect->spell.context & 0x80) == 0) {
            return;
        }
        target = scan_actor_along_heading(
            owner,
            owner_sprite->tile_x,
            owner_sprite->tile_y,
            owner->facing,
            (s16)get_spell_range(9));
        owner->target = target;
        if (target == 0) {
            owner->target_tile_x = owner_sprite->tile_x;
            owner->target_tile_y = owner_sprite->tile_y;
        } else {
            sprite = NODE_HEADER(target)->sprite;
            if ((sprite->flags & 0x8000) != 0) {
                if ((source_render->flags & 0x8000) != 0) {
                    apply_attack_power_and_element_effects(
                        owner->target,
                        10,
                        effect->spell.variant,
                        4,
                        owner->facing,
                        owner,
                        2);
                    effect->spell.phase = 5;
                    return;
                }
            }
            owner->target_tile_x = sprite->tile_x;
            owner->target_tile_y = sprite->tile_y;
        }
        {
            if (resolve_record_orientation_or_fallback(
                owner_start->sprite->source,
                owner_start->sprite, &delta, 0) == 0) {
                delta.z = 0;
                delta.y = 0;
                delta.x = 0;
            }
            {
                s32 target_x;
                motion->x.w.i =
                    owner_start->position->x.w.i + delta.x;
                motion->y.w.i =
                    owner_start->position->y.w.i + delta.y;
                motion->z.w.i =
                    owner_start->position->z.w.i + delta.z;
                effect->wait_ticks = 8;
                {
                    target_x = owner->target_tile_x;
                    {
                        motion->velocity_x.w.i =
                            delta_axis(target_x, motion->x.w.i);
                    }
                }
                motion->velocity_x.v /= (s16)effect->wait_ticks;
                {
                    target_x = owner->target_tile_y;
                    {
                        motion->velocity_y.w.i =
                            delta_axis(target_x, motion->y.w.i);
                    }
                }
                motion->velocity_y.v /= (s16)effect->wait_ticks;
                motion->velocity_z.w.i = (s16)sample_terrain_surface_height(
                    (u16)motion->x.w.i,
                    (u16)motion->y.w.i,
                    owner_start->position->z.w.i - 48) -
                    ((u16)motion->z.w.i + 176);
            }
            motion->velocity_z.v /= (s16)effect->wait_ticks;
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            effect->spell.phase++;
            return;
        }
    }

    case 1:
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        state = effect->wait_ticks - 1;
        effect->wait_ticks = state;
        if ((state << 16) > 0) {
            return;
        }
        {
            target_timer = 12;
            state = effect->spell.phase;
            effect->wait_ticks = target_timer;
            effect->spell.phase = state + 1;
            return;
        }

    case 2:
    {
        state = effect->wait_ticks - 1;
        effect->wait_ticks = state;
        if ((state << 16) > 0) {
            return;
        }
        if (owner->target == 0) {
            effect->wait_ticks = 8;
            effect->spell.phase = 5;
            return;
        }
        target_timer = 10;
        state = effect->spell.phase;
        effect->wait_ticks = target_timer;
        effect->spell.phase = state + 1;
        return;
    }

    case 3:
        if ((effect->flags & 0x7FFF) == 0) {
            spawned = allocate_list_node(0x201, &scene_object_list_anchor.next);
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
        if ((s16)effect->wait_ticks == 7 &&
            owner->target != 0) {
            apply_attack_power_and_element_effects(
                owner->target,
                10,
                effect->spell.variant,
                4,
                owner->facing,
                owner,
                2);
        }
        particles_left = 20;
        do {
            spawned = allocate_list_node(0x312, &scene_object_list_anchor.next);
            if (spawned != 0) {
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
                {
                    u16 flags = sprite->flags;
                    sprite->scale_y = 0x1000;
                    sprite->scale_x = 0x1000;
                    sprite->tpage_abr = 0x60;
                    sprite->frame_entry = fading_sprite_entries;
                    sprite->flags = flags | 0xC;
                    {
                        void *texture_page = fading_sprite_entries->source;
                        sprite->frame_index = 0;
                        sprite->frame_ticks = 0;
                        sprite->color.word = 0x00404040;
                        sprite->source = texture_page;
                    }
                }
                particle_data->owner = effect;
                particle_data->timer = rand() & 3;
                particle_data->brightness_step = 16;
                particle_data->state = 0;
            }
            particles_left--;
        } while (particles_left >= 0);
        state = effect->wait_ticks - 1;
        effect->wait_ticks = state;
        if ((state << 16) > 0) {
            return;
        }
        {
            u16 timer_reset = 8;
            state_2 = effect->spell.phase;
            effect->wait_ticks = timer_reset;
            effect->spell.phase = state_2 + 1;
            return;
        }

    case 4:
        state = effect->wait_ticks - 1;
        effect->wait_ticks = state;
        if ((state << 16) > 0) {
            return;
        }
        effect->spell.phase++;
        return;

    case 5:
    {
        u16 effect_count;
        if (((s16)effect->flags & 0x8000) != 0) {
            effect_count = effect->flags & 0x7FFF;
            effect->flags = effect_count;
            return;
        }
        g_dungeon_status.active_actor = 0;
        NODE_HEADER(effect)->flags |= 0x8000;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }

        return;
    }
}

/*
 * Advances the two position halfwords, sets successive color words to 0x00808080, then subtracts
 * 0x00202020 from all five. After the color countdown and a three-count delay, marks the effect
 * and global object flags for removal.
 */
void update_staged_color_flash_effect(s32 effect_or_count) {
    /* UNION: The initialized effect local holds the particle pointer used for each stage. */
    union { StagedColorFlashBody *v; } effect = {0};
    s32 i;
    u16 saved;
    u32 position;
    u32 step;
    s32 state;
    void *page;
    FadingProjectileSpellBody *owner;

    effect.v = (StagedColorFlashBody *)effect_or_count;
    page = effect.v->owner;
    owner = page;
    owner->flags |= 0x8000;
    position = (u16)effect.v->position.vx;
    step = effect.v->step_x;
    effect_or_count = (u16)effect.v->ticks;
    position += step;
    effect.v->position.vx = position;
    position = (u16)effect.v->position.vy;
    step = effect.v->step_y;
    saved = effect.v->phase;
    position += step;
    state = (s16)effect.v->phase;
    effect_or_count -= 1;
    effect.v->ticks = effect_or_count;
    effect.v->position.vy = position;
    switch (state) {
    case 0:
        effect_or_count = 7 - (s16)effect_or_count;
        if (effect_or_count < 5) {
            effect.v->colors[effect_or_count] = 0x00808080;
        } else {
            for (i = 4; i >= 0; i--) {
                effect.v->colors[i] += 0xFFDFDFE0;
            }
        }
        if (effect.v->ticks > 0) {
            return;
        }
        effect.v->ticks = 3;
        effect.v->phase += 1;
        return;
    case 1:
        if ((effect_or_count << 16) > 0) {
            return;
        }
        effect.v->phase = saved + 1;
        return;
    case 2:
        NODE_HEADER(effect.v)->flags |= NODE_REMOVE;
        /* BYTES: Keep the page displacement for the object flag block. */
        page = (u8 *)0x80080000;
        ((ObjectFlagBlock *)((u8 *)page + 0x14A0))->flags |= OBJECT_REMOVE_PENDING;
    }
}


/* Draw textured quads with randomized texture and horizontal jitter for each linked effect node. */
s32 draw_layered_vertical_sprite_chain(StagedColorFlashBody *first_node)
{
    u32 uv_choices[4];
    SVECTOR world_pos;
    VerticalSpriteProjection projection;
    StagedColorFlashBody *node;
    StagedColorFlashBody *effect_node;
    ObjectNodeHeader *next_link;
    GameWork *render_state;
    GpuContext *alloc_ctx;
    GpuContext *alloc_ctx_2;
    GpuContext *ot_entry;
    POLY_FT4 *prim;
    ProjectedXY *screen_base;
    ProjectedXY *screen_pos;
    /* The projection scratch address and the height reuse one register. */
    register void *scratch_or_height;
    s32 index_or_jitter;
    s32 depth_bucket;
    u16 half_width;
    u16 jitter_half_width;
    s32 tex_value;
    s32 tex_u_start;
    s32 tex_u_end;
    s32 random_value;
    u16 ot_or_coord;
    u16 vertex_x;
    u16 base_y;
    u16 tip_y;

    u32 tag_mask;
    node = first_node;
    render_state = &g_game_work;
    /* BYTES: sched1/sched2 region barrier or tie: unwrap reorders independent insns (no memory dependence) (ledger/onetrip_loadbearing.jsonl: dungeon/func_81845068). */
    do {
        uv_choices[0] = 0xA0;
        uv_choices[1] = 0x80;
    } while (0);
    screen_base = &projection.endpoints[0];
    uv_choices[2] = 0;
    uv_choices[3] = 0x20;

    do {
        effect_node = node;
        world_pos = node->position;
        index_or_jitter = 0;
        scratch_or_height = &projection.work.word;
        screen_pos = screen_base;
        do {
            depth_bucket = RotTransPers(&world_pos, (s32 *)screen_pos, scratch_or_height, scratch_or_height) - 8;
            screen_pos++;
            index_or_jitter++;
            world_pos.vz += 0xB0;
        } while (index_or_jitter < 2);

        scratch_or_height = (ProjectedXY *)(projection.endpoints[0].y - projection.endpoints[1].y);

        if ((u32)depth_bucket < 0x1E0) {
            alloc_ctx = render_state->draw_buffer;
            prim = alloc_ctx->packetCursor;
            alloc_ctx->packetCursor = (u8 *)prim + 0x34;
            /* BYTES: Copy the full color word before setting the primitive header. */
            *(u32 *)&prim->r0 = 0x00808080;
            SetPolyFT4(prim);
            SetSemiTrans(prim, 1);
            prim->tpage = GetTPage(0, 0, 0x2C0, 0x100);
            prim->clut = GetClut(0xA0, 0x1F7);

            projection.work.word = (s32)scratch_or_height / 6;
            vertex_x = projection.endpoints[0].x;
            half_width = projection.work.half;
            vertex_x += half_width;
            prim->x1 = vertex_x;
            prim->x0 = vertex_x;
            vertex_x = projection.endpoints[0].x - half_width;
            prim->x3 = vertex_x;
            prim->x2 = vertex_x;
            base_y = projection.endpoints[0].y;
            prim->y2 = base_y;
            prim->y0 = base_y;
            tip_y = projection.endpoints[1].y;
            prim->y3 = tip_y;
            prim->y1 = tip_y;

            tex_value = 7 - effect_node->ticks;
            projection.work.word = tex_value;
            ot_entry = (GpuContext *)(depth_bucket * 4);
            tex_u_end = (projection.work.byte & 3) << 5;
            tex_u_start = tex_u_end - 0x80;
            tex_u_end -= 0x61;
            prim->u2 = tex_u_start;
            prim->u0 = tex_u_start;
            prim->u3 = tex_u_end;
            prim->u1 = tex_u_end;
            tex_value = projection.work.word >> 2;
            tex_value <<= 5;
            prim->v3 = tex_value;
            prim->v2 = tex_value;
            prim->v1 = tex_value + 0x1F;
            prim->v0 = tex_value + 0x1F;
            {
                u32 ot_tag;
                tag_mask = 0xFF000000;
                setaddr(prim, getaddr(&render_state->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE + depth_bucket]));
                ot_entry = (GpuContext *)((unsigned long)ot_entry + (long)render_state->draw_buffer);
                ot_tag = ot_entry->orderTag[GPU_ORDER_DEPTH_BASE];
                ot_tag &= tag_mask;
                ot_entry->orderTag[GPU_ORDER_DEPTH_BASE] = ot_tag | ((u32)prim & 0xFFFFFF);
            }
        }

        alloc_ctx_2 = render_state->draw_buffer;
        prim = alloc_ctx_2->packetCursor;
        alloc_ctx_2->packetCursor = (u8 *)prim + 0x34;
        /* BYTES: Copy the full color word before setting the primitive header. */
        *(u32 *)&prim->r0 = 0x00161616;
        SetPolyFT4(prim);
        SetSemiTrans(prim, 1);
        prim->tpage = GetTPage(0, 3, 0x2C0, 0x100);
        prim->clut = GetClut((rand() & 0xF) << 4, 0x1F8);

        index_or_jitter = rand() & 1;
        tex_value = (u8)uv_choices[index_or_jitter];
        prim->u2 = tex_value;
        prim->u0 = tex_value;
        tex_value = (u8)uv_choices[index_or_jitter] + 0x5F;
        prim->u3 = tex_value;
        prim->u1 = tex_value;
        tex_value = (u8)uv_choices[index_or_jitter + 2] + 0x20;
        prim->v1 = tex_value;
        prim->v0 = tex_value;
        tex_value = (u8)uv_choices[index_or_jitter + 2];
        prim->v3 = tex_value;
        prim->v2 = tex_value;

        random_value = rand();
        index_or_jitter = (random_value % 64) - 0x20;
        projection.work.word = (s32)scratch_or_height / 6;
        index_or_jitter = (index_or_jitter >> 1) + (index_or_jitter >> 2);
        ot_or_coord = projection.endpoints[0].x;
        jitter_half_width = projection.work.half;
        vertex_x = ot_or_coord + jitter_half_width + index_or_jitter;
        prim->x1 = vertex_x;
        prim->x0 = vertex_x;
        vertex_x = projection.endpoints[0].x - jitter_half_width + index_or_jitter * 2;
        prim->x3 = vertex_x;
        prim->x2 = vertex_x;
        base_y = projection.endpoints[0].y;
        ot_entry = (GpuContext *)(depth_bucket * 4);
        prim->y2 = base_y;
        prim->y0 = base_y;
        tip_y = projection.endpoints[1].y;
        prim->y3 = tip_y;
        prim->y1 = tip_y;

        {
            u32 ot_tag;
            tag_mask = 0xFF000000;
            setaddr(prim, getaddr(&render_state->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE + depth_bucket]));
            ot_entry = (GpuContext *)((unsigned long)ot_entry + (long)render_state->draw_buffer);
            ot_tag = ot_entry->orderTag[GPU_ORDER_DEPTH_BASE];
            ot_tag &= tag_mask;
            ot_entry->orderTag[GPU_ORDER_DEPTH_BASE] = ot_tag | ((u32)prim & 0xFFFFFF);
        }

    } while (((next_link = NODE_HEADER(node)->chain_next) != 0) && ((node = NODE_BODY(next_link)), 1));

    return 0;
}
#include "shared/game_work.h"

/* Updates effect motion, waits for its timer, then fades its sprite to black. */
void fade_effect_sprite_to_black(FadingProjectileEffectBody *effect, ObjectPosition *motion, SpriteFrameState *sprite) {
    FadingProjectileSpellBody *owner = effect->owner;
    s32 z_velocity;
    s16 state;
    u16 timer;

    owner->flags |= 0x8000;

    z_velocity = motion->velocity_z.v;
    if (z_velocity != 0) {
        z_velocity -= 0x20000;
    }
    motion->velocity_z.v = z_velocity;
    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;

    state = (s16)effect->state;
    switch (state) {
    case 0:
        timer = effect->timer - 1;
        effect->timer = timer;
        if ((s16)timer <= 0) {
            register_node(NODE_HEADER(effect), project_sprite_chain);
            effect->state++;
        }
        break;

    case 1:
        advance_sprite_animation_and_textures(sprite);
        if (sprite->flags & 0x6000) {
            sprite->frame_index = 0;
            sprite->frame_ticks = 0;
        }
        if (sprite->color.c.r <= effect->brightness_step) {
            sprite->color.word = 0;
            NODE_HEADER(effect)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            return;
        }
        {
            u8 brightness = sprite->color.c.b - effect->brightness_step;
            sprite->color.c.b = brightness;
            sprite->color.c.g = brightness;
            sprite->color.c.r = brightness;
        }
        break;
    }
}

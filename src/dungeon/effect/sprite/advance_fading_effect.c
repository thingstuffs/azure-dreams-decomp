#include "dungeon/effect/projected_quad_scratch.h"
#include "dungeon/level/tile_flags.h"
#include "shared/audio_commands.h"
#include "dungeon/actor/spell_resource_ids_data.h"
/* Linked line travel, directional sprite rings, timed fades, and nearby status effects. */
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"
#include "dungeon/effect/sprite/advance_fading_effect.h"
#include "dungeon/effect.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "shared/game_work.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/actor/state.h"
#include "shared/dungeon_height_query.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/data.h"
#include "dungeon/level/terrain_surface_height_api.h"
void (*const dungeon_ovl_188298c_entry)(LinkedTargetEffectBody *ctrl, ObjectPosition *motion, SpriteFrameState *render_data) = update_neapoison_spell;

/* Attempts a status effect on compatible, eligible actors within two tiles of the supplied center. */
void apply_status_to_nearby_actors(s32 x, s32 y, ActorRecord *caster, s32 flags) {
    ActorRecord *actor = dungeon_player_actor;
    x = (s16)x;
    y = (s16)y;
    flags = ((u8)flags >> 2) + 0x10;
    do {
        if (check_entity_interaction_compatibility(caster, actor) != 0) {
            SpriteFrameState *sprite = NODE_HEADER(actor)->sprite;
            if (abs(sprite->tile_x - x) < 3 && abs(sprite->tile_y - y) < 3 && check_actor_targetable(actor) != 0) {
                s32 amount = flags + (generate_random_value() & 3);
                s32 mode = 0x10;
                if (current_spell_effect_variant == 0xFF) mode = 0xFF;
                try_apply_poison_effect(actor, mode, amount);
            }
        }
        actor = NODE_BODY(actor->creature.next_actor_header);
    } while (actor != dungeon_player_actor);
}

/* Expands and fades a sprite, restarts at frame 4 after its first completed animation, and removes it
   after the second. */
void fade_sprite_and_replay_once(RisingReplaySpriteBody *body, ObjectPosition *unused_position, SpriteFrameState *sprite)
{
    u16 size;
    u8 brightness;

    body->owner->child_updates++;
    size = sprite->scale_y + 0x400;
    brightness = sprite->color.c.b - 4;
    sprite->scale_x = sprite->scale_y = size;
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
    advance_sprite_animation_and_textures(sprite);

    if (sprite->flags & SPRITE_ANIM_DONE) {
        if (body->replayed != 0) {
            NODE_MARK_REMOVE(body);
            return;
        } else {
            select_record_entry_and_value(sprite, rising_sprite_entries, 4);
            body->replayed = 1;
        }
    }
}

/* Creates a gray sprite at the source's horizontal coordinates with a randomized vertical offset. */
void spawn_expanding_sprite_above_source(LinkedTargetEffectBody *owner, ObjectPosition *origin)
{
    s32 roll;
    /* The sprite and position share one address temporary across the calls. */
    void *component;
    SpriteFrameState *render;
    ObjectPosition *position;
    int white;
    ObjectNodeHeader *obj;
    RisingReplaySpriteBody *body;

    obj = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (obj != 0) {
        body = NODE_BODY(obj);
        body->owner = owner;
        obj->update_callback = fade_sprite_and_replay_once;
        component = obj->sprite;
        render = component;
        body->replayed = 0;
        white = COLOR_NEUTRAL_LEVEL;
        render->color.c.r = render->color.c.g = render->color.c.b = white;
        select_record_entry_and_value(render, rising_sprite_entries, 0);
        render->scale_x = render->scale_y = ONE;
        render->clut = CLUT_ID(176, 504);
        render->tpage_abr |= BLEND_ADD_QUARTER;
        render->flags = render->flags | (SPRITE_SEMI_TRANS | SPRITE_SET_SEMI_TRANS | SPRITE_OWN_CLUT);
        register_node(obj, project_sprite_chain);
        component = obj->position;
        rand();
        position = component;
        position->x.w.i = origin->x.w.i;
        position->y.w.i = origin->y.w.i;
        roll = rand();
        position->z.w.i = ((u16)origin->z.w.i - 0x40) - (roll % 16);
    }
}

/* Advances sprite animation, spawns a child at update 10, and removes the effect when its animation
   finishes. */
void animate_and_spawn_expanding_sprite(RadiusDirectionalEffectsBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    LinkedTargetEffectBody *linked_object;

    linked_object = body->owner;
    linked_object->child_updates++;
    advance_sprite_animation_and_textures(sprite);
    body->update_count++;
    if (body->update_count == 0xA) {
        spawn_expanding_sprite_above_source(body->owner, position);
    }
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(body);
    }
}

/* Creates a center sprite or sprites along eight radial tile directions, stopping each direction at
   blocked terrain. */
void create_radius_directional_effects(LinkedTargetEffectBody *owner, ObjectPosition *origin, s16 radius_arg, u8 *blocked_dirs) {
    s16 target_y;
    s16 target_x;
    s32 source_y;
    s32 source_x;
    s32 direction;
    SpriteFrameState *effect_data;
    RadiusDirectionalEffectsBody *body;
    ObjectPosition *position;
    ObjectNodeHeader *effect;
    s16 tile_x;
    s16 tile_dy;
    s16 origin_z;

    if (radius_arg == 0) {
        effect = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (effect != 0) {
            effect_data = effect->sprite;
            effect->update_callback = animate_and_spawn_expanding_sprite;
            body = NODE_BODY(effect);
            body->owner = owner;
            body->update_count = 0;
            effect_data->color.c.r = effect_data->color.c.g = effect_data->color.c.b = COLOR_NEUTRAL_LEVEL;
            select_record_entry_and_value(effect_data, countdown_sprite_entries, 0);
            effect_data->scale_x = ONE;
            effect_data->scale_y = ONE * 3;
            effect_data->clut = CLUT_ID(176, 504);
            effect_data->tpage_abr |= BLEND_ADD;
            effect_data->flags |= SPRITE_SEMI_TRANS | SPRITE_SET_SEMI_TRANS | SPRITE_OWN_CLUT;
            register_node(effect, project_sprite_chain);
            position = effect->position;
            position->x.w.i = origin->x.w.i;
            position->y.w.i = origin->y.w.i;
            position->z.w.i = origin->z.w.i;
        }
    } else {
        for (direction = 0; direction < DIRECTION_COUNT; direction++) {
            if (blocked_dirs[direction] == 0) {
                source_x = origin->x.w.i;
                tile_x = (source_x / TILE_SIZE) + (dir_step_x[direction] * radius_arg);
                source_y = origin->y.w.i;
                tile_dy = (source_y / TILE_SIZE) + dir_step_y[direction] * radius_arg;
                origin_z = origin->z.w.i;
                target_x = tile_center(tile_x);
                target_y = tile_center(tile_dy);
                if (is_position_blocked_or_without_floor(target_x & 0xFFE0, target_y & 0xFFE0, origin_z) != 0) {
                    blocked_dirs[direction] = 1;
                    continue;
                }
                effect = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
                if (effect != 0) {
                    effect_data = effect->sprite;
                    effect->update_callback = animate_and_spawn_expanding_sprite;
                    body = NODE_BODY(effect);
                    body->owner = owner;
                    body->update_count = 0;
                    effect_data->color.c.r = effect_data->color.c.g = effect_data->color.c.b = 0x40;
                    select_record_entry_and_value(effect_data, countdown_sprite_entries, 0);
                    effect_data->scale_x = ONE;
                    effect_data->scale_y = ONE * 3 / 2;
                    effect_data->clut = CLUT_ID(176, 504);
                    effect_data->tpage_abr |= BLEND_ADD;
                    effect_data->flags |= SPRITE_SEMI_TRANS | SPRITE_SET_SEMI_TRANS | SPRITE_OWN_CLUT;
                    register_node(effect, project_sprite_chain);
                    position = effect->position;
                    position->x.w.i = target_x;
                    position->y.w.i = target_y;
                    position->z.w.i = origin->z.w.i;
                    position->z.w.i = get_surface_height_at_record(position);
                }
            }
        }
    }
}

/* Returns the end-minus-start difference as a 32-bit value. */
static __inline__ s32 first_delta_s32_s32(s32 end, s32 start)
{
    return end - start;
}

/* Interpolates and projects a shaded line, then links it into the depth ordering table. */
s32 project_and_queue_shaded_line(LinkedTargetEffectBody *line, SpriteFrameState *unused_sprite)
{
    s32 line_red;
    ProjectedQuadScratch *scratch = PROJECTED_QUAD_SCRATCH;
    LINE_G2 *packet;
    s32 *projection_out_a;
    s32 *projection_out_b;
    Fixed1616 delta;
    s32 mask_or_phase;
    s32 phase_or_depth;
    s32 multiplier;
    s32 y;
    s32 first_z;
    s32 second_z;
    GpuContext *render_ctx = g_game_work.draw_buffer;
    s32 end_clip_x0;
    s32 end_mask;
    s32 end_clip_y0;
    s32 end_clip_z0;
    s32 end_step_x;
    s32 end_step_y;
    s32 end_old_z;
    s32 level;
    s32 start_x0;
    s32 start_mask;
    s32 start_y0;
    s32 start_z0;
    s32 start_step_x;
    s32 start_step_y;
    s32 end_z_2;
    s32 k;
    s32 k23;

    scratch->ordering_table = &render_ctx->orderTag[GPU_ORDER_DEPTH_BASE];
    packet = render_ctx->packetCursor;
    render_ctx->packetCursor = packet + 1;

    setlen(packet, GPU_LINE_G2_LENGTH);
    packet->code = GPU_LINE_G2;

    scratch->vertices[0].vx = line->saved.x.w.i;
    scratch->vertices[0].vy = line->saved.y.w.i;
    scratch->vertices[0].vz = line->saved.z.w.i;
    scratch->vertices[1].vx = line->target.x.w.i;
    scratch->vertices[1].vy = line->target.y.w.i;
    scratch->vertices[1].vz = line->target.z.w.i;

    phase_or_depth = line->timer - 1;
    switch (phase_or_depth) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        delta.v = first_delta_s32_s32((u16)scratch->vertices[1].vx, (end_clip_x0 = (u16)scratch->vertices[0].vx))
        << 16;
        delta.v >>= 3;
        delta.v *= line->timer + 1;

        end_clip_y0 = (u16)scratch->vertices[0].vy;
        end_mask = 0xFFFF0000;
        end_step_x = (delta.v & end_mask) >> 16;
        delta.w.i = scratch->vertices[1].vy - end_clip_y0;
        delta.v &= end_mask;
        scratch->vertices[1].vx = end_clip_x0 + end_step_x;
        delta.v >>= 3;
        delta.v *= line->timer + 1;

        end_old_z = (u16)scratch->vertices[1].vz;
        end_clip_z0 = (u16)scratch->vertices[0].vz;
        end_step_y = delta.w.i;
        delta.w.i = end_old_z - end_clip_z0;
        delta.v &= end_mask;
        scratch->vertices[1].vy = end_clip_y0 + end_step_y;
        delta.v >>= 3;
        delta.v *= line->timer + 1;
        end_clip_z0 += delta.w.i;
        scratch->vertices[1].vz = end_clip_z0;

        mask_or_phase = line->timer;
        multiplier = 15;
        level = mask_or_phase + 1;
        line_red = (level * multiplier);
        multiplier = 23;
        y = level * multiplier;
        level = 0x40;
        packet->r0 = level;
        packet->g0 = level;
        packet->b0 = level;
        level -= (7 - mask_or_phase) * 8;
        multiplier = line_red + 0x40;
        packet->g1 = level;
        packet->r1 = multiplier;
        multiplier = y + 0x40;
        packet->b1 = multiplier;
        break;
    case 7:
        packet->r0 = 0x40;
        packet->g0 = 0x40;
        packet->b0 = 0x40;
        packet->r1 = 0x7F;
        packet->g1 = 0;
        packet->b1 = 0xFF;
        break;
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
        delta.v = first_delta_s32_s32((u16)scratch->vertices[1].vx, (start_x0 = (u16)scratch->vertices[0].vx))
        << 16;
        delta.v >>= 3;
        delta.v *= line->timer - 7;

        start_y0 = (u16)scratch->vertices[0].vy;
        start_mask = 0xFFFF0000;
        start_step_x = (delta.v & start_mask) >> 16;
        delta.w.i = scratch->vertices[1].vy - start_y0;
        delta.v &= start_mask;
        scratch->vertices[0].vx = start_x0 + start_step_x;
        delta.v >>= 3;
        delta.v *= line->timer - 7;

        end_z_2 = (u16)scratch->vertices[1].vz;
        start_z0 = (u16)scratch->vertices[0].vz;
        start_step_y = delta.w.i;
        delta.w.i = end_z_2 - start_z0;
        delta.v &= start_mask;
        scratch->vertices[0].vy = start_y0 + start_step_y;
        delta.v >>= 3;
        delta.v *= line->timer - 7;
        start_z0 += delta.w.i;
        scratch->vertices[0].vz = start_z0;

        y = line->timer;
        k = 15;
        mask_or_phase = y - 7;
        line_red = (mask_or_phase * k);
        k23 = 23;
        mask_or_phase *= k23;
        packet->g1 = 0;
        packet->g0 = (k - y) * 8;
        multiplier = 0x7F;
        packet->r1 = multiplier;
        multiplier = 0xFF;
        packet->b1 = multiplier;
        multiplier = line_red + 0x40;
        packet->r0 = multiplier;
        multiplier = mask_or_phase + 0x40;
        packet->b0 = multiplier;
        break;
    }

    projection_out_a = &scratch->depth_cue;
    projection_out_b = &scratch->gte_flag;
    /* The projector reads a short vector and writes the screen pair as one word. */
    first_z = RotTransPers(&scratch->vertices[0],
                            &scratch->screen[0].word, projection_out_a, projection_out_b);
    scratch->start_depth = first_z;
    second_z = RotTransPers(&scratch->vertices[1],
                             &scratch->screen[1].word, projection_out_a, projection_out_b);
    scratch->end_depth = second_z;

    packet->x0 = scratch->screen[0].parts.x;
    packet->y0 = scratch->screen[0].parts.y;
    packet->x1 = scratch->screen[1].parts.x;
    packet->y1 = scratch->screen[1].parts.y;

    scratch->ot_index = (scratch->start_depth + scratch->end_depth) / 2;
    if (scratch->ot_index < GPU_ORDER_DEPTH_COUNT) {

        addPrim(&scratch->ordering_table[scratch->ot_index], packet);
    }

    return 0;
}

/* spell.phase of the spell that gives a status to the actors around a tile. */
enum AreaStatusSpellPhase {
    AREA_STATUS_BEGIN = 0, /* set the ticks */
    AREA_STATUS_AT_CASTER = 1, /* stay at the caster until it lets the spell go, then choose the tile */
    AREA_STATUS_FLY = 2, /* fly to the tile for 15 ticks and draw a line */
    AREA_STATUS_RINGS = 3, /* create rings of effects for 24 ticks */
    AREA_STATUS_APPLY = 4, /* wait 36 ticks, then set the status */
    AREA_STATUS_WAIT_PARTS = 5, /* wait until no part was updated, then remove */
};

/* Moves a line effect to a linked actor or forward tile, emits radial sprites, and applies a nearby status effect. */
void update_neapoison_spell(LinkedTargetEffectBody *ctrl, ObjectPosition *motion, SpriteFrameState *sprite)
{
    ActorRecord *root;
    s16 effect_tick;
    ObjectPosition *endpoint; /* where the target stands, or the point ahead of the caster */
    ObjectNodeHeader *source;
    SpriteFrameState *lookup;
    SpriteFrameState *source_sprite;
    ObjectPosition *root_motion;

    ActorRecord *linked_root;
    SVECTOR delta;
    u16 final_x;
    u16 final_y;
    s32 step;
    s32 diff;
    s32 start_coord;
    s16 floor_height;
    s16 cell_x;
    s16 cell_y;
    u16 start_z;
    s32 state;

    state = ctrl->spell.phase;
    root = ctrl->spell.caster;
    ctrl->timer++;
    switch (state) {
    case AREA_STATUS_BEGIN:
        ctrl->timer = 0;
        ctrl->spell.phase++;
        ctrl->direction = FACING_DIRECTION(root->creature.facing);
        for (step = 0; step < 8; step++) {
            ctrl->slots[step] = 0;
        }
        sprite->color.word = COLOR_NEUTRAL;

    /* fallthrough */
    case AREA_STATUS_AT_CASTER:
        source = NODE_HEADER(root);
        if (get_sprite_attachment_offset(source->sprite->source,
                                                   source->sprite, &delta, 0) == 0) {
            if (!(source->sprite->flags & SPRITE_OFFSCREEN)) {
                break;
            }
        }

        root_motion = source->position;
        motion->x.w.i = root_motion->x.w.i;
        motion->y.w.i = root_motion->y.w.i;
        start_z = root_motion->z.w.i;
        motion->z.w.i = start_z;
        if (!(source->sprite->flags & SPRITE_OFFSCREEN)) {
            motion->x.w.i += delta.vx;
            motion->y.w.i += delta.vy;
            motion->z.w.i += delta.vz;
        } else {
            motion->z.w.i = start_z - 64;
        }
        if (!(*ctrl->spell.context & ACTION_SPELL_RELEASED)) {
            break;
        }

        ctrl->saved = *motion;
        linked_root = root->creature.target;
        if (linked_root != 0) {
            endpoint = NODE_HEADER(linked_root)->position;

            start_coord = motion->x.w.i;
            delta.vx = abs(endpoint->x.w.i - start_coord);
            delta.vy = abs(endpoint->y.w.i - motion->y.w.i);

            linked_root = root->creature.target;
            start_coord = motion->z.w.i;
            delta.vz = abs(linked_root->creature.ground_height - start_coord);

            linked_root = root->creature.target;
            lookup = NODE_HEADER(linked_root)->sprite;
            ctrl->cell_x = lookup->tile_x;
            ctrl->cell_y = lookup->tile_y;

            ctrl->target.x.v = endpoint->x.v;
            ctrl->target.y.v = endpoint->y.v;
            linked_root = root->creature.target;
            diff = (u16)linked_root->creature.ground_height;
            ctrl->target.z.w.frac = 0;
            ctrl->target.z.w.i = diff;

            motion->velocity_x.v = (ctrl->target.x.v - motion->x.v) / 15;
            motion->velocity_y.v = (ctrl->target.y.v - motion->y.v) / 15;
            motion->velocity_z.v = (ctrl->target.z.v - motion->z.v) / 15;
        } else {
            step = 0;
            source_sprite = source->sprite;
            cell_x = source_sprite->tile_x;
            cell_y = source_sprite->tile_y;
            final_x = cell_x;
            final_y = cell_y;

            do {
                s16 *x_step;
                s32 probe_z;
                s32 direction;
                u16 root_z;
                s32 direction_2;

                if (is_next_tile_blocked_or_without_floor(tile_origin(cell_x), tile_origin(cell_y),
                                       root->creature.ground_height,
                                       ctrl->direction << DIRECTION_SHIFT) != 0) {
                    break;
                }

                direction = ctrl->direction;
                root_z = root->creature.ground_height;
                x_step = &dir_step_x[direction];
                probe_z = root_z - HEIGHT_STEP;
                floor_height = sample_terrain_surface_height(tile_center(cell_x + *x_step),
                    tile_center(cell_y + dir_step_y[direction]),
                                             probe_z);
                if (floor_height > TERRAIN_NO_FLOOR) {
                    break;
                }
                if ((s16)(floor_height - root->creature.ground_height) < -63) {
                    break;
                }

                direction_2 = ctrl->direction;
                step++;
                cell_x += dir_step_x[direction_2];
                cell_y += dir_step_y[direction_2];
                final_x = cell_x;
                final_y = cell_y;
            } while (step < 8);

            endpoint = &ctrl->target;

            endpoint->z.v = 0;
            endpoint->y.v = 0;
            endpoint->x.v = 0;
            endpoint->x.w.i = ((final_x << 16) >> 10) + TILE_SIZE / 2;
            endpoint->y.w.i = ((final_y << 16) >> 10) + TILE_SIZE / 2;
            endpoint->z.w.i = TERRAIN_FROM_TOP;
            endpoint->z.w.i = sample_terrain_surface_height(endpoint->x.w.i, endpoint->y.w.i, TERRAIN_FROM_TOP);
            if (endpoint->z.w.i > TERRAIN_NO_FLOOR) {
                endpoint->z.w.i = motion->z.w.i + 32;
            }

            motion->velocity_x.v = (ctrl->target.x.v - motion->x.v) / 15;
            motion->velocity_y.v = (ctrl->target.y.v - motion->y.v) / 15;
            motion->velocity_z.v = (ctrl->target.z.v - motion->z.v) / 15;
            ctrl->cell_x = final_x;
            ctrl->cell_y = final_y;
        }
        ctrl->timer = 0;
        ctrl->spell.phase++;
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        break;

    case AREA_STATUS_FLY:
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        project_and_queue_shaded_line(ctrl, sprite);
        if (ctrl->timer < 15) {
            break;
        }
        ctrl->timer = 0;
        ctrl->spell.phase++;
        create_radius_directional_effects(ctrl, motion, 0, &ctrl->slots[0]);
        break;

    case AREA_STATUS_RINGS:
        effect_tick = (u16)ctrl->timer;
        if ((effect_tick & 7) == 0) {
            create_radius_directional_effects(ctrl, motion, effect_tick >> 3, &ctrl->slots[0]);
        }
        if (ctrl->timer < 24) {
            break;
        }
        ctrl->timer = 0;
        ctrl->spell.phase++;
        break;

    case AREA_STATUS_APPLY:
        if (ctrl->timer < 36) {
            break;
        }
        apply_status_to_nearby_actors(ctrl->cell_x, ctrl->cell_y, root, ctrl->spell.variant);
        ctrl->timer = 0;
        ctrl->spell.phase++;
        break;

    case AREA_STATUS_WAIT_PARTS:
        if (ctrl->child_updates == 0) {
            g_dungeon_status.active_actor = 0;
            NODE_MARK_REMOVE(ctrl);
        }

    /* fallthrough */
    default:
        break;
    }

    ctrl->child_updates = 0;
}

#include "dungeon/effect/sprite.h"
#include "dungeon/effect/screen.h"
#include "shared/gpu_packets.h"
#include "common.h"
#include "shared/vector.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"
#include "sdk/libc.h"
#include "dungeon/spell/thunder_wave.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_projectile_views.h"
#include "shared/object_node.h"
#include "shared/tile_object.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_status.h"
#include "dungeon/item.h"
#include "engine/scene.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "dungeon/effect/particle/vertex_transform.h"
#include "slus.h"
#include "dungeon/system.h"
#include "dungeon/effect/sprite/moving_entries.h"
#include "dungeon/effect/spell_effect.h"
#include "shared/entity_objects.h"
#include "shared/dungeon_moving_views.h"
#include "shared/audio_commands.h"
#include "shared/actor_property_flags.h"
#include "shared/game_work.h"
#include "dungeon/effect.h"
#include "dungeon/effect/particle.h"

enum {
    TRAIL_EMITTER_START = 0,
    TRAIL_EMITTER_FOLLOW_AND_EMIT = 1,
    TRAIL_EMITTER_CATCH_UP = 2
};
enum {
    THUNDER_BOLT_HALF_REACH = 0,
    THUNDER_BOLT_EXTENDED = 1,
    THUNDER_BOLT_FINAL_PASS = 2
};
enum {
    THUNDER_SPARK_REGISTER = 0,
    THUNDER_SPARK_RESHUFFLE = 1,
    THUNDER_SPARK_REMOVE = 2
};
#define TRAIL_COLUMN_MASK 3
#define TRAIL_PROJECTION_SLOTS 6
#define THUNDER_SEGMENTS 4
#define THUNDER_PALETTE_MASK 0xF

/* Timed target effects, jittered intermediate points, and linked trail quad rendering. */

/* The module's entry pointer, the first word of its read-only data. The state table of the switch below
 * follows it, and then the code. */

void (*const thunder_wave_entry)(FadingProjectileSpellBody *, ObjectPosition *) = update_thunder_wave_spell;

/* spell.phase of the spell. */
enum JitteredPointsPhase {
    JITTERED_POINTS_BEGIN = 0, /* aim at the target */
    JITTERED_POINTS_WAIT_RELEASE = 1, /* wait until the caster lets the spell go */
    JITTERED_POINTS_CHASE = 2, /* let the particles run toward the player for ten ticks */
    JITTERED_POINTS_HIT = 3, /* wait 11 ticks: with seven left create the points if there is a target, with four left do the damage; with the player off screen go on at once, even before the points and the damage */
    JITTERED_POINTS_HOLD = 4, /* wait 20 ticks */
    JITTERED_POINTS_WAIT_PARTS = 5, /* wait until no part is left, then remove */
};

/* Scan up to seven tiles ahead of the player. Start the emitter on release, then time the bolt and wind attack. The
 * hit can be skipped if the player is off screen. */
void update_thunder_wave_spell(FadingProjectileSpellBody *sequence, ObjectPosition *out_position) {
    ActorRecord *owner = sequence->spell.caster;
    SpriteFrameState *owner_sprite = NODE_HEADER(owner)->sprite;
    ObjectNodeHeader *node;
    ObjectNodeHeader *owner_object = NODE_HEADER(owner);
    s32 state;
    ActorRecord *target_body;
    ActorRecord *player;
    SVECTOR position_offset;
    JitteredPointSequenceBody *emitter;
    SpriteFrameState *sprite;
    s32 sound_status;
    s32 sound;
    u16 ticks;
    s16 timer_left;
    u16 cleanup_delay;
    s16 signed_flags;
    u16 child_activity;

    state = sequence->spell.phase;
    sequence->wait_ticks--;
    switch (state) {
    case JITTERED_POINTS_BEGIN:
        ((PlayerRecord *)primary_actor_record)->special_attack = PLAYER_ATTACK_SKIP_NORMAL;
        ((PlayerRecord *)primary_actor_record)->trail_sprite_source = NULL;

        out_position->x.v = owner_object->position->x.v;
        out_position->y.v = owner_object->position->y.v;
        out_position->z.v = owner_object->position->z.v;

        target_body = scan_actor_along_heading(primary_actor_record,
                                               reference_tile_object.tile_x,
                                               reference_tile_object.tile_y,
                                               primary_actor_record->creature.facing,
                                               7);
        owner->creature.target = target_body;
        if (target_body == NULL) {
            owner->creature.target_tile_x = owner_sprite->tile_x;
            owner->creature.target_tile_y = owner_sprite->tile_y;
        } else {
            sprite = NODE_HEADER(target_body)->sprite;
            owner->creature.target_tile_x = sprite->tile_x;
            owner->creature.target_tile_y = sprite->tile_y;
        }

        sequence->spell.phase++;
    /* fallthrough */
    case JITTERED_POINTS_WAIT_RELEASE:
        if ((*sequence->spell.context & ACTION_SPELL_RELEASED) == 0) {
            return;
        }

        player = primary_actor_record;
        sequence->wait_ticks = 10;
        player->action_data.halves.high--;
        player->tail.player.attack_spell_id = sequence->spell.spell_id;
        node = alloc_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
        if (node != NULL) {
            if (get_sprite_attachment_offset(owner_object->sprite->source,
                                             owner_object->sprite, &position_offset, 0) == NULL) {
                position_offset.vx = position_offset.vy = position_offset.vz = 0;
            }
            node->update_callback = update_player_attachment_emitter;
            register_node(node, project_sprite_chain);
            sprite = node->sprite;

            node->position->x.v =
                owner_object->position->x.v + (position_offset.vx << 16);
            node->position->y.v =
                owner_object->position->y.v + (position_offset.vy << 16);
            node->position->z.v =
                owner_object->position->z.v + (position_offset.vz << 16);

            emitter = NODE_BODY(node);
            emitter->origin.vx = node->position->x.w.i;
            emitter->origin.vy = node->position->y.w.i;
            emitter->origin.vz = node->position->z.w.i;

            sprite->scale_x = sprite->scale_y = ONE;
            sprite->tpage_abr = BLEND_ADD;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            sprite->frame_entry = moving_sprite_entries;
            sprite->source = moving_sprite_entries[0].source;
            sprite->frame_index = 0;
            sprite->frame_ticks = 0;
            sprite->color.word = 0x00606060;
            emitter->owner = sequence;
            emitter->stage = 0;
        }
        sequence->spell.phase++;
        return;

    case JITTERED_POINTS_CHASE:
        if (sequence->wait_ticks > 0) {
            return;
        }
        sound_status = read_sound_mode_blocking_status(SOUND_KIND_STREAM);
        if (sound_status != SOUND_STATUS_PAUSED) {
            sound = AUDIO_PLAY_CD_CUE;
        } else {
            sound = AUDIO_RESUME_CD;
        }
        play_sound_if_enabled(sound);
        ticks = 10;
        sequence->wait_ticks = ticks;
        sequence->spell.phase++;
        return;

    case JITTERED_POINTS_HIT:
        timer_left = sequence->wait_ticks;
        if (timer_left == 7) {
            if (owner->creature.target != NULL) {
                node = alloc_list_node(NODE_ANIMATION | NODE_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
                if (node != NULL) {
                    SpriteTrailBody *trail = NODE_BODY(node);
                    ActorRecord *target_object;
                    node->update_callback = update_jittered_effect_points;
                    register_node(node, draw_chained_trail_quads);
                    target_object = owner->creature.target;
                    trail->phase = THUNDER_BOLT_HALF_REACH;
                    trail->anim_frame = 0;
                    trail->tex_width = trail->tex_height = EFFECT_STRIP_CELL_SPAN;
                    trail->target = target_object;
                    trail->tpage = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, PARTICLE_PAGE_X, PARTICLE_PAGE_Y);
                    trail->clut = GetClut(96, EFFECT_PALETTE_ROW_Y);
                    trail->color = 0x00404040;
                    trail->owner = sequence;
                }
            }
        }
        if (sequence->wait_ticks == 4) {
            apply_attack_power_and_element_effects(owner->creature.target,
                                                   10,
                                                   sequence->spell.variant,
                                                   ACTOR_ELEMENT_WIND | HIT_NOT_REFLECTED,
                                                   primary_actor_record->creature.facing,
                                                   owner,
                                                   2);
        }
        if ((reference_tile_object.flags & SPRITE_OFFSCREEN) == 0 &&
            sequence->wait_ticks >= 0) {
            return;
        }
        cleanup_delay = 20;
        sequence->wait_ticks = cleanup_delay;
        sequence->spell.phase++;
        return;

    case JITTERED_POINTS_HOLD:
        if (sequence->wait_ticks > 0) {
            return;
        }
        sequence->spell.phase++;
        return;

    case JITTERED_POINTS_WAIT_PARTS:
        signed_flags = sequence->flags;
        child_activity = sequence->flags;
        if ((signed_flags & SPELL_PART_ALIVE) != 0) {
            sequence->flags = child_activity & ~SPELL_PART_ALIVE;
            return;
        }
        g_dungeon_status.active_actor = NULL;
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        NODE_HEADER(sequence)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;

        return;
    }
}

/* Flies an emitter to the player, trailing streaks on the way, then removes it; keeps the spell marked as having live
 * parts. */
void update_player_attachment_emitter(JitteredPointSequenceBody *body, ObjectPosition *position,
                                      SpriteFrameState *sprite) {
    SVECTOR attachment_offset;
    s16 phase;
    s32 spawn_index;
    SpriteTrailBody *trail;
    ObjectNodeHeader *effect;
    FadingProjectileSpellBody *owner;

    owner = body->owner;
    body->stage_ticks--;
    owner->flags |= SPELL_PART_ALIVE;
    phase = body->stage;
    switch (phase) {
    case TRAIL_EMITTER_START:
        body->stage_ticks = 10;
        body->stage++;
                        /* fall through */
    case TRAIL_EMITTER_FOLLOW_AND_EMIT:
        if (get_sprite_attachment_offset(reference_tile_object.source, &reference_tile_object, &attachment_offset, 0) !=
            NULL) {
            advance_sprite_animation_and_textures(sprite);
            position->x.v +=
                ((attachment_offset.vx + view_reference_entity.x.w.i) - position->x.w.i) << 14;
            position->y.v +=
                ((attachment_offset.vy + view_reference_entity.y.w.i) - position->y.w.i) << 14;
            position->z.v +=
                ((attachment_offset.vz + view_reference_entity.z.w.i) - position->z.w.i) << 14;
            position->z.v -= rsin((body->stage_ticks << 11) / 10) << 9;
            for (spawn_index = 0; spawn_index >= 0; spawn_index--) {
                effect = alloc_list_node(NODE_ANIMATION | NODE_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
                trail = NODE_BODY(effect);
                if (effect != NULL) {
                    SVECTOR *origin;

                    effect->update_callback = update_randomized_intermediate_points;
                    trail->phase = 0;
                    trail->anim_frame = (rand() & 3) + 2;
                    trail->tex_width = trail->tex_height = EFFECT_STRIP_CELL_SPAN;
                    trail->tpage = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, PARTICLE_PAGE_X, PARTICLE_PAGE_Y);
                    trail->color = 0x404040;
                    /* Keep the source address local for the copy into the trail. */
                    origin = &body->origin;
                    memcpy(&trail->points[0], origin, sizeof(trail->points[0]));
                    trail->points[4].vx = position->x.w.i;
                    trail->points[4].vy = position->y.w.i;
                    trail->points[4].vz = position->z.w.i;
                    trail->owner = body->owner;
                }
            }
        }
        if (body->stage_ticks <= 0) {
            body->stage_ticks = 8;
            body->stage++;
        }
        break;
    case TRAIL_EMITTER_CATCH_UP:
        if (get_sprite_attachment_offset(reference_tile_object.source, &reference_tile_object, &attachment_offset, 0) !=
            NULL) {
            advance_sprite_animation_and_textures(sprite);
            position->x.v +=
                ((attachment_offset.vx + view_reference_entity.x.w.i) - position->x.w.i) << 15;
            position->y.v +=
                ((attachment_offset.vy + view_reference_entity.y.w.i) - position->y.w.i) << 15;
            position->z.v +=
                ((attachment_offset.vz + view_reference_entity.z.w.i) - position->z.w.i) << 15;
        }
        if (body->stage_ticks <= 0) {
            NODE_MARK_REMOVE(body);
        }
        break;
    }
}

/* Update the effect's jittered points between endpoints and advance its animation. */
void update_jittered_effect_points(SpriteTrailBody *effect) {
    SVECTOR coord_delta;
    s32 point_index;

    FadingProjectileSpellBody *owner;
    ObjectNodeHeader *target;

    owner = effect->owner;
    target = NODE_HEADER(effect->target);
    owner->flags |= SPELL_PART_ALIVE;
    effect->points[4].vx = target->position->x.w.i;
    effect->points[4].vy = target->position->y.w.i;
    effect->points[4].vz = target->position->z.w.i - 32;
    effect->points[0].vx = view_reference_entity.x.w.i;
    effect->points[0].vy = view_reference_entity.y.w.i;
    effect->points[0].vz = view_reference_entity.z.w.i;
    if (get_sprite_attachment_offset(reference_tile_object.source, &reference_tile_object, &coord_delta, 0) != NULL) {
        effect->points[0].vx += coord_delta.vx;
        effect->points[0].vy += coord_delta.vy;
        effect->points[0].vz += coord_delta.vz;
    }
    coord_delta.vx = (effect->points[4].vx - effect->points[0].vx) >>
                     2;
    coord_delta.vy = (effect->points[4].vy - effect->points[0].vy) >>
                     2;
    coord_delta.vz = (effect->points[4].vz - effect->points[0].vz) >> 2;
    for (point_index = 1; point_index < 4; point_index++) {
        effect->points[point_index].vx =
            ((effect->points[0].vx + (coord_delta.vx * point_index) + (rand() & 0x3F)) - 0x20);
        effect->points[point_index].vy =
            ((effect->points[0].vy + (coord_delta.vy * point_index) + (rand() & 0x3F)) - 0x20);
        effect->points[point_index].vz = ((effect->points[0].vz + (coord_delta.vz * point_index)) - (rand() & 0x3F));
    }
    effect->tex_u = ((effect->anim_frame & TRAIL_COLUMN_MASK) << 5) + EFFECT_STRIP_U_ORIGIN;
    effect->tex_v = (effect->anim_frame >> 2) << 5;
    switch (effect->phase) {
    case THUNDER_BOLT_HALF_REACH:
        effect->points[4].vx = effect->points[0].vx +
                               ((effect->points[4].vx - effect->points[0].vx) >> 1);
        effect->points[4].vy = effect->points[0].vy +
                               ((effect->points[4].vy - effect->points[0].vy) >> 1);
        effect->points[4].vz = effect->points[0].vz +
                               ((effect->points[4].vz - effect->points[0].vz) >> 1);
        effect->phase++;
                        /* fallthrough */
    case THUNDER_BOLT_EXTENDED:
        if (effect->anim_frame >= 6) {
            effect->anim_frame = 2;
            effect->phase++;
        }
        break;
    case THUNDER_BOLT_FINAL_PASS:
        if (effect->anim_frame >= 8) {
            NODE_MARK_REMOVE(effect);
        }
        break;
    }
    effect->anim_frame++;
}

/* Emit each chain node's four trail quads into the display list, depth-sorted into the OT. */
s32 draw_chained_trail_quads(SpriteTrailBody *body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite) {
    SVECTOR probe_or_half_width;
    s32 otz[TRAIL_PROJECTION_SLOTS];
    DVECTOR sxy[TRAIL_PROJECTION_SLOTS] __attribute__((aligned(4))); /* RotTransPers writes whole words. */
    VertexTransformRequest transform;
    s32 p;
    s32 i;
    s32 mid_otz;
    GameWork *game_work;
    POLY_FT4 *poly;
    ObjectNodeHeader *next;
    SpriteTrailBody *trail;
    int dy;
    u8 start_u;
    u8 end_u;
    u8 start_v;
    u8 end_v;
    game_work = &g_game_work;
    do {
        trail = body;
        for (i = 4; i >= 0; i--) {
            otz[i] = RotTransPers(&trail->points[i], (s32 *)&sxy[i], &p, &p) - 8;
        }
        probe_or_half_width.vx = trail->points[0].vx;
        probe_or_half_width.vy = trail->points[0].vy;
        probe_or_half_width.vz = trail->points[0].vz + 48;
        RotTransPers(&probe_or_half_width, (s32 *)&sxy[5], &p, &p);
        probe_or_half_width.vx = 0;
        probe_or_half_width.vz = 0;
        transform.destination = &probe_or_half_width;
        transform.source = &probe_or_half_width;
        transform.rotation.vy = 0;
        transform.rotation.vx = 0;
        transform.translation.vz = 0;
        transform.translation.vy = 0;
        transform.translation.vx = 0;
        transform.rotation_mode = VERTEX_ROT_MATRIX;
        transform.count = 1;
        dy = sxy[0].vy - sxy[5].vy;
        probe_or_half_width.vy = abs(dy);
        transform.rotation.vz = game_work->view.camera_rotation.parts.viewAngle;
        transform_rotated_vertices(&transform);
        for (i = 0; i < THUNDER_SEGMENTS; i++) {
            poly = game_work->draw_buffer->packetCursor;
            game_work->draw_buffer->packetCursor = poly + 1;
            poly->color.word = trail->color;
            SetPolyFT4(poly);
            SetSemiTrans(poly, GPU_SEMITRANS_ON);
            poly->tpage = trail->tpage;
            poly->clut = trail->clut;
            poly->x0 = sxy[i].vx - probe_or_half_width.vx;
            poly->x1 = sxy[i + 1].vx - probe_or_half_width.vx;
            poly->x2 = sxy[i].vx + probe_or_half_width.vx;
            poly->x3 = sxy[i + 1].vx + probe_or_half_width.vx;
            poly->y0 = sxy[i].vy - probe_or_half_width.vy;
            poly->y2 = sxy[i].vy + probe_or_half_width.vy;
            poly->y1 = sxy[i + 1].vy - probe_or_half_width.vy;
            poly->y3 = sxy[i + 1].vy + probe_or_half_width.vy;
            start_u = trail->tex_u;
            poly->u0 = poly->u2 = start_u;
            end_u = start_u + trail->tex_width;
            poly->u1 = poly->u3 = end_u;
            start_v = trail->tex_v;
            poly->v2 = poly->v3 = start_v;
            end_v = start_v + trail->tex_height;
            poly->v0 = poly->v1 = end_v;
            mid_otz = (otz[i] + otz[i + 1]) >> 1;
            p = mid_otz;
            if ((u32)mid_otz < GPU_ORDER_DEPTH_LIMIT) {
                addPrim(&(game_work->draw_buffer->orderTag + GPU_ORDER_DEPTH_BASE)[mid_otz], poly);
            }
        }

        next = NODE_HEADER(body)->chain_next;
        if (next == NULL) {
            break;
        }
        body = NODE_BODY(next);
    } while (1);
    return 0;
}

/* Jitters a trail's inner points, dims it and changes its frame and palette, then removes it on the third update. */
void update_randomized_intermediate_points(SpriteTrailBody *self) {
    s16 point_step[3];
    s32 state;
    s32 point_index;
    ObjectNodeHeader *node;
    FadingProjectileSpellBody *owner;
    s32 (*draw_callback)(SpriteTrailBody *, ObjectPosition *, SpriteFrameState *);

    owner = self->owner;
    owner->flags |= SPELL_PART_ALIVE;

    point_step[0] = (self->points[4].vx - self->points[0].vx) >> 2;
    point_step[1] = (self->points[4].vy - self->points[0].vy) >> 2;
    point_step[2] = (self->points[4].vz - self->points[0].vz) >> 2;

    for (point_index = 1; point_index < 4; point_index++) {
        self->points[point_index].vx = self->points[0].vx + point_step[0] * point_index +
                                       (rand() & 0x3F) - 0x20;
        self->points[point_index].vy = self->points[0].vy + point_step[1] * point_index +
                                       (rand() & 0x3F) - 0x20;
        self->points[point_index].vz = self->points[0].vz + point_step[2] * point_index -
                                       (rand() & 0x3F);
    }

    self->tex_u = ((self->anim_frame & TRAIL_COLUMN_MASK) << 5) + EFFECT_STRIP_U_ORIGIN;
    state = self->phase;
    self->tex_v = (self->anim_frame >> 2) << 5;

    switch (state) {
    case THUNDER_SPARK_REGISTER:
        node = NODE_HEADER(self);
        draw_callback = draw_chained_trail_quads;

        register_node(node, draw_callback);
    /* fallthrough */
    case THUNDER_SPARK_RESHUFFLE:
        self->anim_frame = (rand() & 3) + 2;
        self->color += 0xFFF7F7F8;
        self->clut = GetClut((rand() & THUNDER_PALETTE_MASK) << 4, EFFECT_PALETTE_ROW_Y);
        self->phase++;
        return;
    case THUNDER_SPARK_REMOVE:
        NODE_MARK_REMOVE(self);
        break;
    }
}

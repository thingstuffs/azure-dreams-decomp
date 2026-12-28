#include "dungeon/effect/sprite.h"
#include "dungeon/effect/screen.h"
#include "shared/gpu_packets.h"
#include "common.h"
#include "shared/vector.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"
#include "sdk/libc.h"
#include "modules/dungeon_ovl_19c6800.h"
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
/* Timed target effects, jittered intermediate points, and linked trail quad rendering. */








/* The module's entry pointer, the first word of its read-only data. The state table of the switch below
 * follows it, and then the code. */

void (*const dungeon_19c6800_entry)(AttackSequenceController *, ObjectPosition *) = update_thunder_wave_spell;


/* spell.phase of the spell. */
enum JitteredPointsPhase {
    JITTERED_POINTS_BEGIN = 0, /* aim at the target */
    JITTERED_POINTS_WAIT_RELEASE = 1, /* wait until the caster lets the spell go */
    JITTERED_POINTS_CHASE = 2, /* let the particles run toward the player for ten ticks */
    JITTERED_POINTS_HIT = 3, /* wait 11 ticks: with seven left create the points if there is a target, with four left do the damage; with the player off screen go on at once, even before the points and the damage */
    JITTERED_POINTS_HOLD = 4, /* wait 20 ticks */
    JITTERED_POINTS_WAIT_PARTS = 5, /* wait until no part is left, then remove */
};

/* Runs a timed object creation sequence with visual effects and final cleanup. */
void update_thunder_wave_spell(AttackSequenceController *sequence, ObjectPosition *out_position)
{
    ActorRecord *owner = sequence->spell.caster;
    SpriteFrameState *owner_sprite = NODE_HEADER(owner)->sprite;
    ObjectNodeHeader *record;
    ObjectNodeHeader *owner_object = NODE_HEADER(owner);
    s32 state;
    ActorRecord *target_body;
    ActorRecord *counter_object;
    SVECTOR position_offset;
    JitteredPointSequenceBody *effect_data;
    SpriteFrameState *sprite;
    s32 mode;
    u16 ticks;
    s16 timer_left;
    u16 cleanup_delay;
    s16 signed_flags;
    u16 child_activity;

    state = sequence->spell.phase; sequence->phase_timer--;
    switch (state) {
    case JITTERED_POINTS_BEGIN:
        ((PlayerRecord *)primary_actor_record)->special_attack = 1;
        ((PlayerRecord *)primary_actor_record)->trail_sprite_source = 0;

        out_position->x.v = owner_object->position->x.v;
        out_position->y.v = owner_object->position->y.v;
        out_position->z.v = owner_object->position->z.v;

        target_body = scan_actor_along_heading(primary_actor_record,
                                   reference_tile_object.tile_x,
                                   reference_tile_object.tile_y,
                                   primary_actor_record->creature.facing,
                                   7);
        owner->creature.target = target_body;
        if (target_body == 0) {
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

        counter_object = primary_actor_record;
        sequence->phase_timer = 10;
        counter_object->action_data.halves.high--;
        counter_object->tail.player.attack_spell_id = sequence->spell.spell_id;
        record = allocate_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
        if (record != 0) {
            if (get_sprite_attachment_offset(owner_object->sprite->source,
                              owner_object->sprite, &position_offset, 0) == 0) {
                position_offset.vx = position_offset.vy = position_offset.vz = 0;
            }
            record->update_callback = advance_player_attachment_emitter;
            register_node(record, project_sprite_chain);
            sprite = record->sprite;

            record->position->x.v =
                owner_object->position->x.v + (position_offset.vx << 16);
            record->position->y.v =
                owner_object->position->y.v + (position_offset.vy << 16);
            record->position->z.v =
                owner_object->position->z.v + (position_offset.vz << 16);

            effect_data = NODE_BODY(record);
            effect_data->origin.vx = record->position->x.w.i;
            effect_data->origin.vy = record->position->y.w.i;
            effect_data->origin.vz = record->position->z.w.i;

            sprite->scale_x = sprite->scale_y = ONE;
            sprite->tpage_abr = BLEND_ADD;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            sprite->frame_entry = moving_sprite_entries;
            sprite->source = moving_sprite_entries[0].source;
            sprite->frame_index = 0;
            sprite->frame_ticks = 0;
            sprite->color.word = 0x00606060;
            effect_data->owner = sequence;
            effect_data->stage = 0;
        }
        sequence->spell.phase++;
        return;

    case JITTERED_POINTS_CHASE:
        if (sequence->phase_timer > 0) {
            return;
        }
        mode = read_sound_mode_blocking_status(SOUND_KIND_STREAM);
        if (mode != SOUND_STATUS_PAUSED) {
            mode = AUDIO_PLAY_CD_CUE;
        } else {
            mode = AUDIO_RESUME_CD;
        }
        play_sound_if_enabled(mode);
        ticks = 10;
        sequence->phase_timer = ticks; sequence->spell.phase++;
        return;

    case JITTERED_POINTS_HIT:
        timer_left = sequence->phase_timer;
        if (timer_left == 7) {
            if (owner->creature.target != 0) {
                record = allocate_list_node(NODE_ANIMATION | NODE_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
                if (record != 0) {
                    SpriteTrailBody *child_data = NODE_BODY(record);
                    ActorRecord *target_object;
                    record->update_callback = update_jittered_effect_points;
                    register_node(record, draw_chained_trail_quads);
                    target_object = owner->creature.target;
                    child_data->phase = 0;
                    child_data->anim_frame = 0;
                    child_data->tex_width = child_data->tex_height = 0x1F;
                    child_data->target = target_object;
                    child_data->tpage = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0x2C0, 0x100);
                    child_data->clut = GetClut(0x60, 0x1F8);
                    child_data->color = 0x00404040;
                    child_data->owner = sequence;
                }
            }
        }
        if (sequence->phase_timer == 4) {
            apply_attack_power_and_element_effects(owner->creature.target,
                          10,
                          sequence->spell.variant,
                          ACTOR_ELEMENT_WIND | HIT_NOT_REFLECTED,
                          primary_actor_record->creature.facing,
                          owner,
                          2);
        }
        if ((reference_tile_object.flags & SPRITE_OFFSCREEN) == 0 &&
            sequence->phase_timer >= 0) {
            return;
        }
        cleanup_delay = 20;
        sequence->phase_timer = cleanup_delay; sequence->spell.phase++;
        return;

    case JITTERED_POINTS_HOLD:
        if (sequence->phase_timer > 0) {
            return;
        }
        sequence->spell.phase++;
        return;

    case JITTERED_POINTS_WAIT_PARTS:
        signed_flags = sequence->child_activity;
        child_activity = sequence->child_activity;
        if ((signed_flags & SPELL_PART_ALIVE) != 0) {
            sequence->child_activity = child_activity & ~SPELL_PART_ALIVE;
            return;
        }
        g_dungeon_status.active_actor = 0;
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        NODE_HEADER(sequence)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;

        return;
    }
}












/* Flies an emitter to the player, trailing streaks on the way, then removes it; keeps the spell marked as having live
 * parts. */
void advance_player_attachment_emitter(JitteredPointSequenceBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    SVECTOR target_pos;
    s16 phase;
    s32 effects_left;
    SpriteTrailBody *effect_data;
    ObjectNodeHeader *effect;
    AttackSequenceController *owner;

    owner = body->owner;
    body->stage_ticks--;
    owner->child_activity |= SPELL_PART_ALIVE;
    phase = body->stage;
    switch (phase) {
    case 0:
        body->stage_ticks = 0xA;
        body->stage++;
                        /* fall through */
    case 1:
        if (get_sprite_attachment_offset(reference_tile_object.source, &reference_tile_object, &target_pos, 0) != 0) {
            advance_sprite_animation_and_textures(sprite);
            position->x.v +=
                ((target_pos.vx + view_reference_entity.x.w.i) - position->x.w.i) << 0xE;
            position->y.v +=
                ((target_pos.vy + view_reference_entity.y.w.i) - position->y.w.i) << 0xE;
            position->z.v +=
                ((target_pos.vz + view_reference_entity.z.w.i) - position->z.w.i) << 0xE;
            effects_left = 0;
            position->z.v -= rsin((body->stage_ticks << 0xB) / 10) << 9;
            do {
                effect = allocate_list_node(NODE_ANIMATION | NODE_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
                effect_data = NODE_BODY(effect);
                if (effect != 0) {
                    SVECTOR *origin;

                    effect->update_callback = update_randomized_intermediate_points;
                    effect_data->phase = 0;
                    effect_data->anim_frame = (rand() & 3) + 2;
                    effect_data->tex_width = effect_data->tex_height = 0x1F;
                    effect_data->tpage = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0x2C0, 0x100);
                    effect_data->color = 0x404040;
                    /* Keep the source address local for the copy into the trail. */
                    origin = &body->origin;
                    memcpy(&effect_data->points[0], origin, sizeof(effect_data->points[0]));
                    effect_data->points[4].vx = position->x.w.i;
                    effect_data->points[4].vy = position->y.w.i;
                    effect_data->points[4].vz = position->z.w.i;
                    effect_data->owner = body->owner;
                }
                effects_left -= 1;
            } while (effects_left >= 0);
        }
        if (body->stage_ticks <= 0) {
            body->stage_ticks = 8;
            body->stage++;
        }
        break;
    case 2:
        if (get_sprite_attachment_offset(reference_tile_object.source, &reference_tile_object, &target_pos, 0) != 0) {
            advance_sprite_animation_and_textures(sprite);
            position->x.v +=
                ((target_pos.vx + view_reference_entity.x.w.i) - position->x.w.i) << 0xF;
            position->y.v +=
                ((target_pos.vy + view_reference_entity.y.w.i) - position->y.w.i) << 0xF;
            position->z.v +=
                ((target_pos.vz + view_reference_entity.z.w.i) - position->z.w.i) << 0xF;
        }
        if (body->stage_ticks <= 0) {
            NODE_MARK_REMOVE(body);
        }
        break;
    }
}




/* true base 0x80024810 (delta 0x7E65D800) */

/* Update the effect's jittered points between endpoints and advance its animation. */
void update_jittered_effect_points(SpriteTrailBody *effect) {
    SVECTOR coord_delta;
    s32 point_index;

    AttackSequenceController *owner;
    ObjectNodeHeader *target;

    owner = effect->owner;
    target = NODE_HEADER(effect->target);
    owner->child_activity |= SPELL_PART_ALIVE;
    effect->points[4].vx = target->position->x.w.i;
    effect->points[4].vy = target->position->y.w.i;
    effect->points[4].vz = target->position->z.w.i - 0x20;
    effect->points[0].vx = view_reference_entity.x.w.i;
    effect->points[0].vy = view_reference_entity.y.w.i;
    effect->points[0].vz = view_reference_entity.z.w.i;
    if (get_sprite_attachment_offset(reference_tile_object.source, &reference_tile_object, &coord_delta, 0) != 0) {
        effect->points[0].vx += coord_delta.vx;
        effect->points[0].vy += coord_delta.vy;
        effect->points[0].vz += coord_delta.vz;
    }
    coord_delta.vx = (effect->points[4].vx - effect->points[0].vx)
        >> 2;
    coord_delta.vy = (effect->points[4].vy - effect->points[0].vy)
        >> 2;
    coord_delta.vz = (effect->points[4].vz - effect->points[0].vz) >> 2;
    for (point_index = 1; point_index < 4; point_index++) {
        effect->points[point_index].vx = ((effect->points[0].vx
            + (coord_delta.vx * point_index) + (rand() & 0x3F)) - 0x20);
        effect->points[point_index].vy = ((effect->points[0].vy
            + (coord_delta.vy * point_index) + (rand() & 0x3F)) - 0x20);
        effect->points[point_index].vz = ((effect->points[0].vz
            + (coord_delta.vz * point_index)) - (rand() & 0x3F));
    }
    effect->tex_u = ((effect->anim_frame & 3) << 5) + 0x80;
    effect->tex_v = (effect->anim_frame >> 2) << 5;
    switch (effect->phase) {
    case 0:
        effect->points[4].vx = effect->points[0].vx
            + ((effect->points[4].vx - effect->points[0].vx) >> 1);
        effect->points[4].vy = effect->points[0].vy
            + ((effect->points[4].vy - effect->points[0].vy) >> 1);
        effect->points[4].vz = effect->points[0].vz
            + ((effect->points[4].vz - effect->points[0].vz) >> 1);
        effect->phase++;
                        /* fallthrough */
    case 1:
        if (effect->anim_frame >= 6) {
            effect->anim_frame = 2;
            effect->phase++;
        }
        break;
    case 2:
        if (effect->anim_frame >= 8) {
            NODE_MARK_REMOVE(effect);
        }
        break;
    }
    effect->anim_frame++;
}


/* Emit each chain node's four trail quads into the display list, depth-sorted into the OT. */
s32 draw_chained_trail_quads(SpriteTrailBody *body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite)
{
    SVECTOR scratch;
    s32 otz[6];
    DVECTOR sxy[6] __attribute__((aligned(4))); /* RotTransPers writes whole words. */
    VertexTransformRequest transform;
    s32 p;
    s32 i;
    s32 mid_otz;
    GameWork *base;
    POLY_FT4 *poly;
    ObjectNodeHeader *next;
    SpriteTrailBody *obj;
    int dy;
    u8 colour_a;
    u8 colour_b;
    u8 colour_c;
    u8 colour_d;
    base = &g_game_work;
    do {
        obj = body;
        for (i = 4; i >= 0; i--) {
            otz[i] = RotTransPers(&obj->points[i], (s32 *)&sxy[i], &p, &p) - 8;
        }
        scratch.vx = obj->points[0].vx;
        scratch.vy = obj->points[0].vy;
        scratch.vz = obj->points[0].vz + 0x30;
        RotTransPers(&scratch, (s32 *)&sxy[5], &p, &p);
        scratch.vx = 0;
        scratch.vz = 0;
        transform.destination = &scratch;
        transform.source = &scratch;
        transform.rotation.vy = 0;
        transform.rotation.vx = 0;
        transform.translation.vz = 0;
        transform.translation.vy = 0;
        transform.translation.vx = 0;
        transform.rotation_mode = 0;
        transform.count = 1;
        dy = sxy[0].vy - sxy[5].vy;
        scratch.vy = abs(dy);
        transform.rotation.vz = base->view.camera_rotation.parts.viewAngle;
        transform_rotated_vertices(&transform);
        for (i = 0; i < 4; i++) {
            poly = base->draw_buffer->packetCursor;
            base->draw_buffer->packetCursor = poly + 1;
            memcpy(&poly->r0, &obj->color, sizeof(obj->color));
            SetPolyFT4(poly);
            SetSemiTrans(poly, 1);
            poly->tpage = obj->tpage;
            poly->clut = obj->clut;
            poly->x0 = sxy[i].vx - scratch.vx;
            poly->x1 = sxy[i + 1].vx - scratch.vx;
            poly->x2 = sxy[i].vx + scratch.vx;
            poly->x3 = sxy[i + 1].vx + scratch.vx;
            poly->y0 = sxy[i].vy - scratch.vy;
            poly->y2 = sxy[i].vy + scratch.vy;
            poly->y1 = sxy[i + 1].vy - scratch.vy;
            poly->y3 = sxy[i + 1].vy + scratch.vy;
            colour_a = obj->tex_u;
            poly->u0 = poly->u2 = colour_a;
            colour_b = colour_a + obj->tex_width;
            poly->u1 = poly->u3 = colour_b;
            colour_c = obj->tex_v;
            poly->v2 = poly->v3 = colour_c;
            colour_d = colour_c + obj->tex_height;
            poly->v0 = poly->v1 = colour_d;
            mid_otz = (otz[i] + otz[i + 1]) >> 1;
            p = mid_otz;
            if ((u32) mid_otz < GPU_ORDER_DEPTH_LIMIT) {
                addPrim(&(base->draw_buffer->orderTag + GPU_ORDER_DEPTH_BASE)[mid_otz], poly);
            }
        }

        next = NODE_HEADER(body)->chain_next;
        if (next == 0) {
            break;
        }
        body = NODE_BODY(next);
    }
    while (1);
    return 0;
}










/* Jitters a trail's inner points, dims it and changes its frame and palette, then removes it on the third update. */
void update_randomized_intermediate_points(SpriteTrailBody *self)
{
    s16 point_step[3];
    s32 state;
    s32 point_index;
    void *object_base;
    AttackSequenceController *linked_object;
    void *message;

    linked_object = self->owner;
    linked_object->child_activity |= SPELL_PART_ALIVE;

    point_step[0] = (self->points[4].vx - self->points[0].vx) >> 2;
    point_step[1] = (self->points[4].vy - self->points[0].vy) >> 2;
    point_step[2] = (self->points[4].vz - self->points[0].vz) >> 2;

    for (point_index = 1; point_index < 4; point_index++) {
        self->points[point_index].vx = self->points[0].vx + point_step[0] * point_index
        + (rand() & 0x3F) - 0x20;
        self->points[point_index].vy = self->points[0].vy + point_step[1] * point_index
        + (rand() & 0x3F) - 0x20;
        self->points[point_index].vz = self->points[0].vz + point_step[2] * point_index
        - (rand() & 0x3F);
    }

    self->tex_u = ((self->anim_frame & 3) << 5) + 0x80;
    state = self->phase;
    self->tex_v = (self->anim_frame >> 2) << 5;

    switch (state) {
    case 0:
        object_base = NODE_HEADER(self);
        message = draw_chained_trail_quads;

        register_node(object_base, message);
    /* fallthrough */
    case 1:
        self->anim_frame = (rand() & 3) + 2;
        self->color += 0xFFF7F7F8;
        self->clut = GetClut((rand() & 0xF) << 4, 0x1F8);
        self->phase++;
        return;
    case 2:
        NODE_MARK_REMOVE(self);
        break;
    }
}

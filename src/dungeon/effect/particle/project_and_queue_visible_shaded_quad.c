#include "dungeon/effect/projected_quad_scratch.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/sprite/fading_entries.h"
#include "shared/object_node_flags.h"
#include "shared/audio_commands.h"
/* Visible shaded quad and point rendering, jittered sprites, and timed emission sequences. */
#include "dungeon/effect/particle/project_and_queue_visible_shaded_quad.h"
#include "shared/dungeon_effect_views.h"
#include "shared/sprite_frame_state.h"
#include "engine/graphics.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "sdk/memory.h"
#include "slus.h"
#include "shared/object_flags.h"
#include "dungeon/system.h"
#include "shared/game_work.h"
#include "sdk/libgte_matrix.h"
#include "shared/gpu_packets.h"
#include "sdk/libgpu_packets.h"
#include "sdk/libgpu_types.h"
#include "dungeon/effect/shaded_quad_scratch.h"
#include "engine/graphics/sprite_scratch.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "modules/dungeon_native_abi.h"
#include "shared/dungeon_moving_views.h"
#include "shared/slus_callbacks.h"
#include "shared/entity_height_offsets.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"

void (* const dungeon_1990800_entry)(FadingSpriteSequenceBody *, ObjectPosition *, SpriteFrameState *) = run_fading_sprite_sequence;


typedef s32 (*FadingSequenceDrawCallback)(FadingSequenceChildBody *record, ObjectPosition *transform,
                                         SpriteFrameState *sprite);

/* Project and enqueue a shaded quad if its depth and screen bounds are visible. */
void project_and_queue_visible_shaded_quad(FadingSequenceChildBody *quad, ObjectPosition *position, SpriteFrameState *sprite, s16 depth_bias)
{
    GpuContext *render_context;
    ShadedQuadScratch *scratch = SHADED_QUAD_SCRATCH;
    DR_MODE *mode;
    ProjectedShadedQuad *packet;
    SpritePartTexture *texture;
    s32 depth;
    u16 draw_flags;
    u8 tex_flags;
    GameWork *render_state_ptr = &g_game_work;
    MATRIX matrix;

    scratch->ordering_table = &g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->local_matrix.t[0] = position->x.w.i;
    scratch->local_matrix.t[1] = position->y.w.i;
    scratch->local_matrix.t[2] = position->z.w.i;
    sprite->flags |= SPRITE_OFFSCREEN;

    PushMatrix();

    scratch->scale.vx = scratch->scale.vy = scratch->scale.vz = 0x2000;
    scratch->angles.vx = sprite->angle_x;
    scratch->angles.vz = sprite->angle_z;
    scratch->angles.vy = sprite->angle_y;
    RotMatrix(&scratch->angles, &scratch->local_matrix);
    ReadRotMatrix(&matrix);
    CompMatrix(&matrix, &scratch->local_matrix, &scratch->composed_matrix);
    ScaleMatrix(&scratch->composed_matrix, &scratch->scale);
    SetTransMatrix(&scratch->composed_matrix);
    SetRotMatrix(&scratch->composed_matrix);

    texture = sprite->source;
    scratch->render_flags = sprite->flags;

    mode = g_game_work.draw_buffer->packetCursor;
    g_game_work.draw_buffer->packetCursor = mode + 1;
    SetDrawMode(mode, 0, 0, GetTPage(0, 0, 0, 0) & 0xFFFF, 0);
    addPrim(&g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE], mode);

    render_context = g_game_work.draw_buffer;
    packet = render_context->packetCursor;
    render_context->packetCursor = packet + 1;

    scratch->vertices[0].vx = quad->vertices[0].x;
    scratch->vertices[1].vx = quad->vertices[1].x;
    scratch->vertices[2].vx = quad->vertices[2].x;
    scratch->vertices[3].vx = quad->vertices[3].x;
    scratch->vertices[0].vy = quad->vertices[0].y;
    scratch->vertices[1].vy = quad->vertices[1].y;
    scratch->vertices[2].vy = quad->vertices[2].y;
    scratch->vertices[3].vy = quad->vertices[3].y;
    scratch->vertices[0].vz = quad->vertices[0].z;
    scratch->vertices[1].vz = quad->vertices[1].z;
    scratch->vertices[2].vz = quad->vertices[2].z;
    scratch->vertices[3].vz = quad->vertices[3].z;

    depth = RotAverage4(&scratch->vertices[0], &scratch->vertices[1],
                          &scratch->vertices[2], &scratch->vertices[3],
                          &packet->xy0.word, &packet->xy1.word,
                          &packet->xy2.word, &packet->xy3.word,
                          &scratch->depth_cue, &scratch->gte_flag) - depth_bias - 6;
    scratch->ot_index = depth;

    if ((u32)depth < 0x1E0) {
        if ((((u16)(packet->xy0.parts.x + 0x20) < 0x181) &&
             ((u16)(packet->xy0.parts.y + 0x20) < 0x121)) |
            (((u16)(packet->xy1.parts.x + 0x20) < 0x181) &&
             ((u16)(packet->xy1.parts.y + 0x20) < 0x121)) |
            (((u16)(packet->xy2.parts.x + 0x20) < 0x181) &&
             ((u16)(packet->xy2.parts.y + 0x20) < 0x121)) |
            (((u16)(packet->xy3.parts.x + 0x20) < 0x181) &&
             ((u16)(packet->xy3.parts.y + 0x20) < 0x121))) {
            sprite->flags &= ~SPRITE_OFFSCREEN;
            tex_flags = texture->code;
            sprite->color.c.code = tex_flags;
            draw_flags = scratch->render_flags;
            if (draw_flags & 8) {
                sprite->color.c.code = (draw_flags & 4) ?
                    (tex_flags | 2) : (tex_flags & 0xFD);
            }

            packet->color0.word = quad->colors[0].word;
            packet->color1.word = quad->colors[1].word;
            packet->color2.word = quad->colors[2].word;
            packet->color3.word = quad->colors[3].word;
            setlen(packet, 8);
            packet->color0.c.code = 0x3A;

            addPrim(&scratch->ordering_table[scratch->ot_index], packet);

            mode = render_state_ptr->draw_buffer->packetCursor;
            render_state_ptr->draw_buffer->packetCursor = mode + 1;
            SetDrawMode(mode, 0, 0, GetTPage(0, 1, 0, 0) & 0xFFFF, 0);
            addPrim(&scratch->ordering_table[scratch->ot_index], mode);
        }
    }

    PopMatrix();
}

/* Complete callable clone in selector 59. */

/* Draw each linked record with zero depth bias; the next record is chained through each header's
 * chain_next link, and its node supplies the transform and object pointers. */
s32 draw_linked_records_zero_depth_bias(FadingSequenceChildBody *quad, ObjectPosition *transform, SpriteFrameState *sprite) {
    ObjectNodeHeader *node;

    for (;;) {
        project_and_queue_visible_shaded_quad(quad, transform, sprite, 0);
        node = NODE_HEADER(quad)->chain_next;
        if (node == 0) {
            return 0;
        }
        quad = NODE_BODY(node);
        transform = node->position;
        sprite = node->sprite;
    }
}

/* Complete callable clone in selector 59. */

/* Position the point is projected from: three 4-byte slots, only the second halfword of each is used. */

/* The effect point's record (the object header precedes it). */


/*
 * Projects a colored point and links its drawing packets into the ordering table.
 *
 * Shaded point primitive (code 0x6A, 3 words).
 */
s32 project_scaled_colored_point(RisingPointEffectBody *body, ObjectPosition *position)
{
    GpuContext **state_ptr;
    SpriteQuadScratch *scratch;
    GpuContext *render_state;
    ProjectedPointPacket *packet;
    DR_MODE *mode_packet;
    ObjectNodeHeader *node;
    u8 blue;
    u32 depth_index;

    render_state = g_game_work.draw_buffer;
    state_ptr = &g_game_work.draw_buffer;
    scratch = SPRITE_SCRATCH;
    scratch->packet_cursor = render_state->packetCursor;
    scratch->ordering_table = &render_state->orderTag[GPU_ORDER_DEPTH_BASE];
    do {
        packet = scratch->packet_cursor;
        scratch->position.vx = position->x.w.i;
        scratch->position.vy = position->y.w.i;
        scratch->position.vz = position->z.w.i;
        scratch->packet_cursor = packet + 1;

        depth_index = RotTransPers(&scratch->position, &packet->xy, &scratch->depth_cue, &scratch->gte_flag);
        scratch->sort_depth = depth_index;
        if (depth_index < 0x1E0U) {
            packet->color.word = body->color;
            packet->color.c.r = (packet->color.c.r * body->scale) / body->scale_max;
            packet->color.c.g = (packet->color.c.g * body->scale) / body->scale_max;
            blue = (packet->color.c.b * body->scale) / body->scale_max;
            setlen(packet, 2);
            packet->color.c.code = 0x6A;
            packet->color.c.b = blue;

            addPrim(&scratch->ordering_table[scratch->sort_depth], packet);

            mode_packet = scratch->packet_cursor;
            scratch->packet_cursor = mode_packet + 1;
            SetDrawMode(mode_packet, 0, 0, GetTPage(0, 1, 0, 0) & 0xFFFF, 0);

            addPrim(&scratch->ordering_table[scratch->sort_depth], mode_packet);
        }

        node = NODE_HEADER(body)->chain_next;
        body = NODE_BODY(node);
        if (node == 0) {
            break;
        }
        position = node->position;
    } while (1);
    (*state_ptr)->packetCursor = scratch->packet_cursor;
    return 0;
}

/* Complete callable clone in selector 59. */

/* Adjust height conditionally and set flags when the countdown reaches zero or below. */
void advance_rising_quad_countdown(RisingPointEffectBody *body, ObjectPosition *position)
{
    fading_quad_effect_updated = 1;
    if (position->z.w.i <
        sample_terrain_surface_height(position->x.w.i, position->y.w.i, position->z.w.i + 2)) {
        position->z.v += body->height_step;
    }

    body->scale -= 4;
    if (body->scale <= 0) {
        NODE_MARK_REMOVE(body);
    }
}

/* Complete callable clone in selector 59. */


/* Position block (three 4-byte slots, only the second halfword of each is used). */

extern s32 rand();

/* Spawn and initialize an effect at a randomly offset position relative to the source. */
void spawn_jittered_rising_quad(
    ObjectNodeHeader *parent,
    s32 direction,
    s32 property_28,
    s16 property_52,
    s16 x_offset,
    s16 y_offset,
    s16 z_offset)
{
    ObjectNodeHeader *effect;
    RisingPointEffectBody *record;
    u16 jitter;
    u16 effect_pos;

    effect = allocate_list_node(NODE_WITH_PLAIN_SPRITE | NODE_EVICTABLE, &parent->next);
    if (effect != NULL) {
        effect->update_callback = advance_rising_quad_countdown;
        jitter = rand() & 0x1F;
        effect_pos = parent->position->x.w.i + jitter;
        effect_pos += x_offset - 0x10;
        effect->position->x.w.i = effect_pos;

        jitter = rand() & 0x1F;
        effect_pos = parent->position->y.w.i + jitter;
        effect_pos += y_offset - 0x10;
        effect->position->y.w.i = effect_pos;

        jitter = rand() & 0x1F;
        record = NODE_BODY(effect);
        effect_pos = parent->position->z.w.i + jitter;
        effect_pos += z_offset - 0x10;
        effect->position->z.w.i = effect_pos;
        record->direction = direction;
        record->scale = property_52;
        record->scale_max = property_52;
        register_node(effect, project_scaled_colored_point);
        record->height_step = rand() + 0x10000;
        record->color = property_28;
    }
}

/* Decrement the timer, fade the sprite colour, follow the base position, and flag removal at zero. */
void follow_origin_and_fade_sprite(OriginFollowingFadeSpriteBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 scale_factor;
    s16 ticks_left;
    ObjectPosition *base_position;

    ticks_left = body->ticks_remaining - 1;
    scale_factor = (ticks_left * 128) / body->fade_divisor;
    fading_quad_effect_updated = 1;
    body->ticks_remaining = ticks_left;
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = scale_factor;

    base_position = body->base_position;
    position->x.w.i = body->offset_x;
    position->y.w.i = body->offset_y;
    position->z.w.i = body->offset_z;
    position->x.w.i += base_position->x.w.i;
    position->y.w.i += base_position->y.w.i;
    position->z.w.i += base_position->z.w.i;

    if (body->ticks_remaining <= 0) {
        NODE_MARK_REMOVE(body);
    }
}


/* Advance a timed effect, update its intensity and motion, and flag completion. */
void update_fading_quad_effect(QuarterColorFadeBody *effect, ObjectPosition *motion, SpriteFrameState *sprite)
{
    s32 intensity;

    fading_quad_effect_updated = 1;
    effect->timer--;
    effect->phase++;
    if (effect->phase == 2) {
        effect->phase = 0;
        advance_sprite_animation_and_textures(sprite);
    }
    intensity = (effect->timer << 7) / effect->divisor;
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = intensity;
    motion->z.v += motion->velocity_z.v;
    if (effect->timer <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}


/* Advance the fade, scale four vertex colors, and flag completion when the timer expires. */
void fade_timed_quad_vertices(FadingSequenceChildBody *fade)
{
    s32 vertex_index;
    s16 ticks_left;

    vertex_index = 0;
    fading_quad_effect_updated = 1;
    ticks_left = --fade->ticks_left;
    for (; vertex_index < 4; vertex_index++) {
        fade->colors[vertex_index].c.r =
            fade->initial_colors[vertex_index].c.r * fade->ticks_left /
            fade->duration;
        fade->colors[vertex_index].c.g =
            fade->initial_colors[vertex_index].c.g * fade->ticks_left /
            fade->duration;
        fade->colors[vertex_index].c.b =
            fade->initial_colors[vertex_index].c.b * fade->ticks_left /
            fade->duration;
    }
    if (fade->ticks_left <= 0) {
        NODE_MARK_REMOVE(fade);
    }
}


/* Advance an effect's fade and mark it finished when its countdown expires. */
void fade_and_spin_sprite_until_expired(FadingSequenceChildBody *fade, ObjectPosition *unused_position, SpriteFrameState *sprite)
{
    s32 intensity;
    s16 ticks_left;

    ticks_left = fade->ticks_left - 1;
    intensity = ((ticks_left << 16) >> 9) / fade->duration;
    fading_quad_effect_updated = 1;
    fade->ticks_left = ticks_left;
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = intensity;
    fade->sprite_source.offset_x--;
    sprite->angle_z += fade->angle_step;
    if (fade->ticks_left <= 0) {
        NODE_MARK_REMOVE(fade);
    }
}


/* Advances a timed visual update and sets completion flags when the countdown expires. */
void pulse_timed_visual_brightness(FadingSequenceChildBody *effect, ObjectPosition *position, SpriteFrameState *visual)
{
    s32 ticks_left;
    u16 field_value;

    fading_quad_effect_updated = 1;
    ticks_left = --effect->ticks_left;
    if ((u32)ticks_left < 20U) {
        switch (ticks_left) {
        case 0: case 9: case 10: case 19:
            field_value = 0x20;
            break;
        case 1: case 8: case 11: case 18:
            field_value = 0x35;
            break;
        case 2: case 7: case 12: case 17:
            field_value = 0x50;
            break;
        case 3: case 6: case 13: case 16:
            field_value = 0x65;
            break;
        case 4: case 5: case 14: case 15:
            field_value = COLOR_NEUTRAL_LEVEL;
            break;
        }
        visual->color.c.r = visual->color.c.g = visual->color.c.b = field_value;
    }
    visual->angle_z += 400;
    if (effect->ticks_left > 0) {
        return;
    }
    field_value = NODE_HEADER(effect)->flags | NODE_REMOVE;
    NODE_HEADER(effect)->flags = field_value;
    object_flag_block.flags |= OBJECT_REMOVE_PENDING;
}

struct Dst;
struct Elem;

s32 rand();

/* Creates a sprite object with randomized offsets from the source position. */
void create_fading_jittered_sprite(FadingSpriteSequenceBody *sequence, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, s16 base_x, s16 base_y, s16 base_z) {
    s32 random_value;
    SpriteFrameState *sprite;
    SpriteFrameState *render_sprite;
    ObjectPosition *position;
    ObjectNodeHeader *object;
    QuarterColorFadeBody *object_data;

    object = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != 0) {
        u16 x_2;
        u16 y_2;
        u16 z_2;

        object_data = NODE_BODY(object);
        object_data->timer = 0x14;
        object_data->divisor = 0x14;
        object->update_callback = update_fading_quad_effect;
        register_node(object, project_sprite_chain);
        sprite = object->sprite;
        sprite->tpage_abr = BLEND_ADD;
        sprite->depth_bias = 0;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        position = object->position;
        position->x.w.i = base_x;
        position->y.w.i = base_y;
        position->z.w.i = base_z;
        position->x.w.i += sequence->origin_x;
        position->y.w.i += sequence->origin_y;
        position->z.w.i += sequence->origin_z;
        random_value = rand(sprite);
        x_2 = position->x.w.i;
        x_2 -= 7;
        x_2 += random_value & 0xF;
        position->x.w.i = x_2;
        random_value = rand();
        y_2 = position->y.w.i;
        y_2 -= 7;
        y_2 += random_value & 0xF;
        position->y.w.i = y_2;
        random_value = rand();
        position->velocity_z.v = 0x20000;
        z_2 = position->z.w.i;
        z_2 -= 7;
        z_2 += random_value & 0xF;
        position->z.w.i = z_2;
        render_sprite = object->sprite;
        render_sprite->scale_x = render_sprite->scale_y = ONE;
        render_sprite->color.c.r = render_sprite->color.c.g = render_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        render_sprite->clut = CLUT_ID(224, 503);
        render_sprite->flags |= SPRITE_OWN_CLUT;
        select_record_entry_and_value(render_sprite, fading_sprite_entries, 0);
    }
}

s32 rand();

typedef struct {
    s32 y;
    s32 z;
} OffsetYZ;

/* Creates an effect at a randomized offset from the origin and initializes its rendering data. */
void create_origin_following_fade_sprite(FadingSpriteSequenceBody *unused_0, ObjectPosition *origin, SpriteFrameState *unused_sprite, s32 offset_x, OffsetYZ offset_yz) {
    u16 jittered_x;
    u16 coord;
    s32 random_value;
    SpriteFrameState *render_data;
    OriginFollowingFadeSpriteBody *effect_state;
    ObjectNodeHeader *effect;
    ObjectPosition *position;
    s32 initial_y = offset_yz.y;
    s32 initial_z = offset_yz.z;
    effect = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect != NULL) {
        effect_state = NODE_BODY(effect);
        effect_state->ticks_remaining = 0x1E;
        effect_state->fade_divisor = 0x1E;
        effect_state->offset_x = offset_x;
        effect_state->offset_y = initial_y;
        effect_state->offset_z = initial_z;
        effect_state->base_position = origin;
        effect->update_callback = follow_origin_and_fade_sprite;
        register_node(effect, project_sprite_chain);
        render_data = effect->sprite;
        render_data->tpage_abr = BLEND_ADD;
        render_data->depth_bias = 6;
        render_data->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        offset_x = (s32)effect->position;
        random_value = rand();
        coord = effect_state->offset_x;
        coord -= 0x10;
        effect_state->offset_x = coord + (random_value & 0x1F);
        random_value = rand();
        coord = effect_state->offset_y;
        coord -= 0x10;
        effect_state->offset_y = coord + (random_value & 0x1F);
        random_value = rand();
        coord = effect_state->offset_z;
        jittered_x = effect_state->offset_x;
        coord -= 0x10;
        effect_state->offset_z = coord + (random_value & 0x1F);
        position = (ObjectPosition *)offset_x;
        position->x.w.i = jittered_x;
        position->y.w.i = effect_state->offset_y;
        position->z.w.i = effect_state->offset_z;
        position->x.w.i += origin->x.w.i;
        position->y.w.i += origin->y.w.i;
        position->z.w.i += origin->z.w.i;
        render_data = effect->sprite;
        render_data->scale_x = render_data->scale_y = ONE / 2;
        render_data->color.c.r = render_data->color.c.g = render_data->color.c.b = COLOR_NEUTRAL_LEVEL;
        memcpy(effect_state->sprite_source, origin_following_fade_sprite_source, sizeof(effect_state->sprite_source));
        render_data->source = effect_state->sprite_source;
    }
}



extern s32 rand(void);

/* spell.phase of the spell. */
enum FadingSequencePhase {
    FADING_SEQUENCE_BEGIN = 0, /* set up */
    FADING_SEQUENCE_WAIT_RELEASE = 1, /* wait until the caster lets the spell go */
    FADING_SEQUENCE_CAST = 2, /* create the parts of the effect in 33 ticks */
    FADING_SEQUENCE_RISE = 3, /* let sprites rise at the target, wait 17 ticks; with the player off screen go on at once */
    FADING_SEQUENCE_WAIT_PARTS = 4, /* wait until no part is left, then remove */
};

/* Advance the effect sequence, spawning sprites and particles along its sampled path. */
void run_fading_sprite_sequence(FadingSpriteSequenceBody *effect, ObjectPosition *owner, SpriteFrameState *context)
{
    ObjectPosition *position;
    FadingSequenceChildBody *effect_data_m;
    ObjectNodeHeader *effect_obj;
    u32 light_color;
    u32 light_color_2;
    u32 dark_color;
    ActorRecord *player_2;
    u16 heading;
    s32 step;
    s32 segment;
    effect->frame_count++;
    switch (effect->spell.phase) {
    case FADING_SEQUENCE_BEGIN:
        ((PlayerRecord *)primary_actor_record)->trail_sprite_source = 0;
        primary_actor_record->action_timer = 20;
        reference_tile_object.depth_bias = 6;
        effect->spell.phase++;
        effect->origin_x = view_reference_entity.x.w.i;
        effect->origin_y = view_reference_entity.y.w.i;
        effect->origin_z = view_reference_entity.z.w.i;
        fading_quad_effect_updated = 1;
    /* fallthrough */
    case FADING_SEQUENCE_WAIT_RELEASE:
        if ((*effect->spell.context & 0x80) == 0) {
            return;
        }
        player_2 = primary_actor_record;
        effect->countdown = 33;
        player_2->action_data.halves.high--;
        player_2->tail.player.attack_spell_id = effect->spell.spell_id;
        heading = primary_actor_record->facing;
        effect->spell.phase++;
        effect->frame_count = 0;
        effect->direction = FACING_DIRECTION(heading);
        return;

    case FADING_SEQUENCE_CAST:
        effect->countdown--;
        if (effect->countdown <= 0) {
            effect->countdown = 16;
            effect->spell.phase++;
            return;
        }
        if (effect->countdown == 26) {
            if (read_sound_mode_blocking_status(4) != 2) {
                play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            } else {
                play_sound_if_enabled(AUDIO_RESUME_CD);
            }
        }

        if (effect->countdown >= 5 && effect->countdown <= 23) {
            if (get_sprite_attachment_vector(
                reference_tile_object.source, &reference_tile_object,
                (SVECTOR *)&effect->attachment, 0) != 0) {
                for (step = 0; step < 2; step++) {
                    spawn_jittered_rising_quad(NODE_HEADER(primary_actor_record), 0,
                                  0xE04040, (rand() & 0x3F) | 0x40,
                                  effect->attachment.x,
                                  effect->attachment.y,
                                  effect->attachment.z);
                }
            }
        }

        if (effect->countdown == 24) {
            if (get_sprite_attachment_vector(reference_tile_object.source, &reference_tile_object,
                              (SVECTOR *)&effect->attachment, 0) != 0) {
                SpriteFrameState *sprite;
                ObjectPosition *world_pos;

                effect_obj = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
                if (effect_obj != 0) {
                    effect_data_m = NODE_BODY(effect_obj);
                    effect_data_m->ticks_left = 20;
                    effect_data_m->duration = 20;
                    effect_obj->update_callback = pulse_timed_visual_brightness;
                    register_node(effect_obj, project_sprite_chain);
                    sprite = effect_obj->sprite;
                    world_pos = &view_reference_entity;
                    sprite->tpage_abr = BLEND_ADD_QUARTER;
                    sprite->flags = sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
                    position = effect_obj->position;
                    position->x.w.i = effect->attachment.x +
                                          world_pos->x.w.i;
                    position->y.w.i = effect->attachment.y +
                                          world_pos->y.w.i;
                    position->z.w.i = effect->attachment.z +
                                           world_pos->z.w.i;
                    sprite = effect_obj->sprite;
                    sprite->scale_x = sprite->scale_y = ONE;
                    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0x20;
                    effect_data_m->sprite_source = fading_sprite_sequence_source;
                    sprite->source = &effect_data_m->sprite_source;
                }
            }
        }

        if (effect->countdown >= 10) {
            return;
        }
        if (effect->countdown >= 6) {
            return;
        }
        if (effect->countdown == 3) {
            return;
        }
        segment = effect->countdown == 4;
        if (effect->countdown == 2) {
            segment = 2;
        }
        if (effect->countdown == 1) {
            segment = 3;
        }
        if (get_sprite_attachment_vector(reference_tile_object.source, &reference_tile_object,
                          (SVECTOR *)&effect->attachment, 0) != 0) {
            if (effect->countdown == 1) {
                effect->attachment.z = -12;
            }
            effect->points[segment * 2].x = effect->attachment.x / 2 + (view_reference_entity.x.w.i
                - effect->origin_x) / 2;
            effect->points[segment * 2].y = effect->attachment.y / 2 + (view_reference_entity.y.w.i
                - effect->origin_y) / 2;
            effect->points[segment * 2].z = effect->attachment.z / 2 + (view_reference_entity.z.w.i
                - effect->origin_z) / 2;
            effect->points[segment * 2 + 1].x = effect->attachment.x / 4 + (view_reference_entity.x.w.i
                - effect->origin_x) / 2;
            effect->points[segment * 2 + 1].y = effect->attachment.y / 4 + (view_reference_entity.y.w.i
                - effect->origin_y) / 2;
            effect->points[segment * 2 + 1].z = effect->attachment.z / 4 + (view_reference_entity.z.w.i
                - effect->origin_z) / 2;
        }

        if (effect->countdown == 4) {
            FadingSequenceChildBody *effect_data;
            effect_obj = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
            effect_data = NODE_BODY(effect_obj);
            if (effect_obj != 0) {
                SpriteFrameState *sprite;
                light_color_2 = 0x00E0E0E0;
                dark_color = 0x00804020;
                effect_data->initial_colors[0].word = light_color_2;
                effect_data->initial_colors[3].word = effect_data->initial_colors[2].word = dark_color;
                effect_data->initial_colors[1].word = light_color_2;
                effect_data->ticks_left = 20;
                effect_data->duration = 20;
                effect_data->colors[0].word = effect_data->initial_colors[0].word;
                effect_data->colors[1].word = effect_data->initial_colors[1].word;
                effect_data->colors[2].word = effect_data->initial_colors[2].word;
                effect_data->colors[3].word = effect_data->initial_colors[3].word;
                effect_obj->update_callback = fade_timed_quad_vertices;
                register_node(effect_obj, draw_linked_records_zero_depth_bias);
                sprite = effect_obj->sprite;
                sprite->tpage_abr = BLEND_ADD;
                sprite->flags = sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
                effect_data->vertices[0].x = effect->points[2].x;
                effect_data->vertices[0].y = effect->points[2].y;
                effect_data->vertices[0].z = effect->points[2].z;
                effect_data->vertices[1].x = effect->points[0].x;
                effect_data->vertices[1].y = effect->points[0].y;
                effect_data->vertices[1].z = effect->points[0].z;
                effect_data->vertices[2].x = effect->points[3].x;
                effect_data->vertices[2].y = effect->points[3].y;
                effect_data->vertices[2].z = effect->points[3].z;
                effect_data->vertices[3].x = effect->points[1].x;
                effect_data->vertices[3].y = effect->points[1].y;
                effect_data->vertices[3].z = effect->points[1].z;
                position = effect_obj->position;
                position->x.w.i = effect->origin_x;
                position->y.w.i = effect->origin_y;
                position->z.w.i = effect->origin_z;
                sprite = effect_obj->sprite;
                sprite->scale_x = sprite->scale_y = ONE;
                sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                effect_data->sprite_source = visible_quad_payload_template;
                sprite->source = &effect_data->sprite_source;
            }
        }
        if (effect->countdown == 2) {
            FadingSequenceChildBody *effect_data;
            effect_obj = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
            effect_data = NODE_BODY(effect_obj);
            if (effect_obj != 0) {
                SpriteFrameState *sprite;
                light_color = 0x00E0E0E0;
                dark_color = 0x00804020;
                effect_data->initial_colors[0].word = 0xE0E0E0;
                effect_data->initial_colors[3].word = effect_data->initial_colors[2].word = 0x804020;
                effect_data->initial_colors[1].word = 0xE0E0E0;
                effect_data->ticks_left = 20;
                effect_data->duration = 20;
                effect_data->colors[0].word = effect_data->initial_colors[0].word;
                effect_data->colors[1].word = effect_data->initial_colors[1].word;
                effect_data->colors[2].word = effect_data->initial_colors[2].word;
                effect_data->colors[3].word = effect_data->initial_colors[3].word;
                effect_obj->update_callback = fade_timed_quad_vertices;
                register_node(effect_obj, draw_linked_records_zero_depth_bias);
                sprite = effect_obj->sprite;
                sprite->tpage_abr = BLEND_ADD;
                sprite->flags = sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
                effect_data->vertices[0].x = effect->points[4].x;
                effect_data->vertices[0].y = effect->points[4].y;
                effect_data->vertices[0].z = effect->points[4].z;
                effect_data->vertices[1].x = effect->points[2].x;
                effect_data->vertices[1].y = effect->points[2].y;
                effect_data->vertices[1].z = effect->points[2].z;
                effect_data->vertices[2].x = effect->points[5].x;
                effect_data->vertices[2].y = effect->points[5].y;
                effect_data->vertices[2].z = effect->points[5].z;
                effect_data->vertices[3].x = effect->points[3].x;
                effect_data->vertices[3].y = effect->points[3].y;
                effect_data->vertices[3].z = effect->points[3].z;
                position = effect_obj->position;
                position->x.w.i = effect->origin_x;
                position->y.w.i = effect->origin_y;
                position->z.w.i = effect->origin_z;
                sprite = effect_obj->sprite;
                sprite->scale_x = sprite->scale_y = ONE;
                sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                effect_data->sprite_source = visible_quad_payload_template;
                sprite->source = &effect_data->sprite_source;
            }
        }
        if (effect->countdown == 1) {
            effect_obj = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
            if (effect_obj != 0) {
                SpriteFrameState *sprite;
                effect_data_m = NODE_BODY(effect_obj);
                light_color = 0x00E0E0E0;
                dark_color = 0x00804020;
                effect_data_m->initial_colors[0].word = 0xE0E0E0;
                effect_data_m->initial_colors[3].word = effect_data_m->initial_colors[2].word = 0x804020;
                effect_data_m->initial_colors[1].word = 0xE0E0E0;
                effect_data_m->ticks_left = 20;
                effect_data_m->duration = 20;
                effect_data_m->colors[0].word = effect_data_m->initial_colors[0].word;
                effect_data_m->colors[1].word = effect_data_m->initial_colors[1].word;
                effect_data_m->colors[2].word = effect_data_m->initial_colors[2].word;
                effect_data_m->colors[3].word = effect_data_m->initial_colors[3].word;
                effect_obj->update_callback = fade_timed_quad_vertices;
                register_node(effect_obj, draw_linked_records_zero_depth_bias);
                sprite = effect_obj->sprite;
                sprite->tpage_abr = BLEND_ADD;
                sprite->flags = sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
                effect_data_m->vertices[0].x = effect->points[6].x;
                effect_data_m->vertices[0].y = effect->points[6].y;
                effect_data_m->vertices[0].z = effect->points[6].z;
                effect_data_m->vertices[1].x = effect->points[4].x;
                effect_data_m->vertices[1].y = effect->points[4].y;
                effect_data_m->vertices[1].z = effect->points[4].z;
                effect_data_m->vertices[2].x = effect->points[7].x;
                effect_data_m->vertices[2].y = effect->points[7].y;
                effect_data_m->vertices[2].z = effect->points[7].z;
                effect_data_m->vertices[3].x = effect->points[5].x;
                effect_data_m->vertices[3].y = effect->points[5].y;
                effect_data_m->vertices[3].z = effect->points[5].z;
                position = effect_obj->position;
                position->x.w.i = effect->origin_x;
                position->y.w.i = effect->origin_y;
                position->z.w.i = effect->origin_z;
                sprite = effect_obj->sprite;
                sprite->scale_x = sprite->scale_y = ONE;
                sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                effect_data_m->sprite_source = visible_quad_payload_template;
                sprite->source = &effect_data_m->sprite_source;
            }
        }

        if (effect->countdown == 4) {
            for (step = 0; step < 6; step++) {
                s32 spawn_x;
                s32 spawn_y;
                s32 spawn_z;
                spawn_x = (s16)((effect->points[2].x +
                          (effect->points[0].x - effect->points[2].x) * step / 6)
                              << 1);
                spawn_y = (s16)((effect->points[2].y +
                          (effect->points[0].y - effect->points[2].y) * step / 6)
                              << 1);
                spawn_z = (s16)((effect->points[2].z +
                          (effect->points[0].z - effect->points[2].z) * step / 6)
                              << 1);
                create_fading_jittered_sprite(effect, owner, context,
                    spawn_x, spawn_y, spawn_z);
            }
        }
        if (effect->countdown == 2) {
            for (step = 0; step < 12; step++) {
                s32 spawn_x;
                s32 spawn_y;
                s32 spawn_z;
                spawn_x = (s16)((effect->points[4].x +
                          (effect->points[2].x - effect->points[4].x) * step / 12)
                              << 1);
                spawn_y = (s16)((effect->points[4].y +
                          (effect->points[2].y - effect->points[4].y) * step / 12)
                              << 1);
                spawn_z = (s16)((effect->points[4].z +
                          (effect->points[2].z - effect->points[4].z) * step / 12)
                              << 1);
                create_fading_jittered_sprite(effect, owner, context,
                    spawn_x, spawn_y, spawn_z);
            }
        }
        if (effect->countdown != 1) {
            return;
        }
        for (step = 0; step < 2; step++) {
            s32 spawn_z;
            spawn_z = (s16)((effect->points[6].z +
                      (effect->points[4].z - effect->points[6].z) * step / 2) << 1);
            create_fading_jittered_sprite(effect, owner, context,
                (effect->points[6].x + (effect->points[4].x - effect->points[6].x) * step / 2) << 1,
                    ((effect->points[6].y + (effect->points[4].y
                    - effect->points[6].y) * step / 2) << 1), spawn_z);
        }
        return;

    case FADING_SEQUENCE_RISE:
    {
        s32 angle;
        ActorRecord *source_obj;
        ObjectPosition *source_owner;
        if (effect->countdown == 16) {
            source_obj = primary_actor_record->target;
            if (source_obj != 0) {
                source_owner = NODE_HEADER(source_obj)->position;
                for (angle = 0; -entity_height_offsets[source_obj->species] < angle; angle -= 15) {
                    create_origin_following_fade_sprite(effect, source_owner, context, 0, (OffsetYZ) {0, (s16)angle});
                }
            }
        }
        if ((reference_tile_object.flags & SPRITE_OFFSCREEN) == 0) {
            effect->countdown--;
            if (effect->countdown >= 0) {
                return;
            }
        }
        effect->spell.phase = FADING_SEQUENCE_WAIT_PARTS;
        return;
    }

    case FADING_SEQUENCE_WAIT_PARTS:
    {
        if (fading_quad_effect_updated == 0) {
            g_dungeon_status.active_actor = 0;
            reference_tile_object.depth_bias = 0;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            NODE_MARK_REMOVE(effect);
            return;
        }
        fading_quad_effect_updated = 0;

    }

    }
}

#include "shared/dungeon_floor.h"
#include "shared/entity.h"
#include "shared/gpu_packets.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_source.h"
#include "dungeon/effect.h"
#include "shared/dungeon_effect_views.h"
#include "shared/audio_commands.h"
#include "dungeon/actor/status.h"
#include "dungeon/effect/sprite/ribbon_entries.h"
#include "slus.h"
#include "shared/slus_callbacks.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
/* Status application, shaded particles, terrain-seeking motion, and rotating target effects. */
#include "dungeon/effect/particle/view_parameter_transition.h"
#include "modules/dungeon_native_abi.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/gpu_packets.h"
#include "shared/game_work.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "shared/entity_height_offsets.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/item/message.h"
#include "dungeon/system.h"
#include "sdk/libgpu.h"
#include "sdk/memory.h"
#include "sdk/abs.h"
#include "sdk/rand.h"
#include "shared/actor_status_flags.h"
#include "dungeon/data.h"

void (*const dungeon_188e800_entry)(MovingColorWork *, ObjectPosition *, SpriteFrameState *) = update_deawall_spell;


const EffectDirectionOffsets transition_direction_offsets = {{
    {32, 0}, {32, 32}, {0, 32}, {-32, 32}, {-32, 0}, {-32, -32}, {0, -32}, {32, -32}
}};




#include "dungeon/effect/screen.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"




/* Applies effect 0x12 to an eligible entity and handles messages for flagged entities. */
#include "dungeon/effect/particle.h"
#include "engine/graphics.h"
#include "dungeon/effect/mesh_callbacks_api.h"

/* Unless a mirror catches it, tries to give the target STATUS_FIRE_PROTECT for a random time; a party member also
 * gets a message. */
void try_apply_fire_protect_status(ActorRecord *entity, s32 effect_param, ActorRecord *actor)
{
    void *message_end;
    void *message_start;

    if (try_reflect_spell_with_mirror(entity, ACTOR_ELEMENT_FIRE, actor) == 0) {
        /*
         * BUG: set_or_clear_actor_status_slot returns a slot index (0..3), or -1 on
         * failure. Testing it as nonzero misreports slot 0 as failure and -1 as success.
         * Slot-0 success instead prints the no-effect message; rejected insertion prints success.
         * try_apply_confusion_status uses the nonnegative success test.
         */
        if ((set_or_clear_actor_status_slot(entity, STATUS_FIRE_PROTECT,
                           get_random_scaled_value(effect_param & 0xFF) + 2) << 16) != 0) {
            if (entity->creature.property_flags & ACTOR_PARTY_MEMBER) {
                display_message_after_actor_name(entity, dungeon_flame_protection_gained_tail_message);
                return;
            }
        } else if (entity->creature.property_flags & ACTOR_PARTY_MEMBER) {
            message_end = get_unused_text_buffer();
            message_start = message_end;
            message_end = expand_text_control_codes(no_effect_target_prefix, message_end);
            message_end = append_entity_display_text(entity, message_end);
            message_end = expand_text_control_codes(no_effect_target_period, message_end);
            clear_byte_and_advance(message_end);
            display_text_with_fullwidth_adjustment(message_start);
        }
    }
}


/* Projects each linked point and queues a brightness-scaled shaded point
 * followed by a draw-mode packet for it. */
s32 draw_linked_brightness_points(PointRecord *first_point, ObjectPosition *first_position, SpriteFrameState *unused_sprite)
{
    PointRecord *point = first_point;
    ObjectPosition *position = first_position;
    GameWork *render_state = &g_game_work;
    GpuContext *render_ctx = g_game_work.draw_buffer;
    void *packet_start;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    PointPacket *tile;
    DR_MODE *draw_mode;
    GpuContext *final_render_ctx;
    s32 draw_page;
    ObjectNodeHeader *next_node;

    packet_start = render_ctx->packetCursor;
    scratch->ordering_table = &render_ctx->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->packet_cursor = packet_start;

    for (;;) {
        tile = scratch->packet_cursor;
        scratch->position.vx = position->x.w.i;
        scratch->position.vy = position->y.w.i;
        scratch->position.vz = position->z.w.i;
        scratch->packet_cursor = tile + 1;
        scratch->sort_depth = RotTransPers(&scratch->position, &tile->xy,
                                       &scratch->depth_cue, &scratch->gte_flag);

        if (scratch->sort_depth < GPU_ORDER_DEPTH_LIMIT) {
            tile->color.word = point->color;

            tile->color.c.r = tile->color.c.r * point->brightness / 256;

            tile->color.c.g = tile->color.c.g * point->brightness / 256;

            tile->color.c.b = tile->color.c.b * point->brightness / 256;

            setlen(tile, GPU_TILE_1_LENGTH);
            tile->color.c.code = GPU_TILE_1 | GPU_CODE_SEMI_TRANS;
            addPrim(&scratch->ordering_table[scratch->sort_depth], tile);

            draw_mode = scratch->packet_cursor;
            scratch->packet_cursor = draw_mode + 1;
            draw_page = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0);
            SetDrawMode(draw_mode, 0, 0, draw_page, 0);

            addPrim(&scratch->ordering_table[scratch->sort_depth], draw_mode);
        }

        next_node = NODE_HEADER(point)->chain_next;
        if (next_node != 0) {
            point = NODE_BODY(next_node);
            position = next_node->position;
            continue;
        }

        break;
    }

    final_render_ctx = render_state->draw_buffer;
    final_render_ctx->packetCursor = scratch->packet_cursor;
    return 0;
}




/* Let the point sink while it is above the ground, dim it and remove it when its brightness runs out. */
void fall_and_fade_attached_point(PointRecord *point, ObjectPosition *position)
{
    attached_particles_alive = 1;
    if (position->z.w.i <
        sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                      position->z.w.i + 2)) {
        position->z.v += 0x20000 + (rand() & 0xFFF);
    }

    point->brightness -= 8;
    if (point->brightness <= 0) {
        NODE_MARK_REMOVE(point);
    }
}


/* Spawn an effect object under the parent node, placed at the parent's
 * position plus a random jitter (0..31 per axis) and the given offsets (minus half the jitter range). */
void spawn_falling_attached_point(ObjectNodeHeader *parent, s16 field_34, s32 field_28, s16 field_52, s16 offset_x,
                   s16 offset_y, s16 offset_z) {
    u32 color = field_28;
    ObjectNodeHeader *spawned;
    PointRecord *fields;
    s32 jitter_x;
    s32 jitter_y;
    s32 jitter_z;
    s16 bias_x;
    s16 bias_y;
    s16 bias_z;
    s16 position_x;
    s16 position_y;
    s16 position_z;
    ObjectPosition *dest_x;
    ObjectPosition *dest_y;
    ObjectPosition *dest_z;

    /* the parent's next slot is the list head the new node links behind */
    spawned = allocate_list_node(NODE_WITH_PLAIN_SPRITE | NODE_EVICTABLE, &parent->next);
    if (spawned != 0) {
        spawned->update_callback = fall_and_fade_attached_point;
        jitter_x = rand() & 0x1F;
        position_x = parent->position->x.w.i;
        dest_x = spawned->position;
        position_x += jitter_x;
        bias_x = offset_x - 0x10;
        position_x += bias_x;
        dest_x->x.w.i = position_x;

        jitter_y = rand() & 0x1F;
        position_y = parent->position->y.w.i;
        dest_y = spawned->position;
        position_y += jitter_y;
        bias_y = offset_y - 0x10;
        position_y += bias_y;
        dest_y->y.w.i = position_y;

        jitter_z = rand();
        jitter_z &= 0x1F;
        position_z = parent->position->z.w.i;
        fields = NODE_BODY(spawned);
        dest_z = spawned->position;
        position_z += jitter_z;
        bias_z = offset_z - 0x10;
        position_z += bias_z;
        dest_z->z.w.i = position_z;
        fields->direction = field_34;
        fields->brightness = field_52;
        register_node(spawned, draw_linked_brightness_points);
        fields->color = color;
    }
}










/* Updates a rotating dungeon effect through delay, contraction, fade, and completion. */
void advance_rotating_fading_effect(RotatingFadeBody *anim, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 fade_angle;
    s16 shrink_angle;
    s16 radius;
    s32 radius_step;
    u8 fade_level;
    s32 first_angle = anim->angle;


    position->x.v = anim->center_x + (anim->radius * rsin((attached_particles_alive = 1,
        first_angle)) * 0x10);
    position->y.v = anim->center_y + (anim->radius * rcos(anim->angle) * 0x10);
    advance_sprite_animation_and_textures(sprite);
    switch (anim->phase) {
    case 0:
        anim->timer--;
        if (anim->timer <= 0) {
            anim->phase++;
        }
        break;
    case 1:
        shrink_angle = anim->angle - anim->angular_step;
        anim->angle = shrink_angle;
        if (shrink_angle < 0) {
            anim->angle = shrink_angle + ANGLE_FULL_TURN;
        }
        if (anim->angular_step < 0x7F8) {
            anim->angular_step += 8;
        }
        radius = anim->radius;
        if (radius >= 0x41) {
            if (radius >= 0x65) {
                radius_step = 3;
            } else if (radius >= 0x47) {
                radius_step = 2;
            } else if (radius >= 0x33) {
                radius_step = 2;
            } else {
                radius_step = 1;
            }
            anim->radius -= radius_step;
            sprite->scale_x -= 0x46;
            sprite->scale_y -= 0x46;
            sprite->color.c.r += 4;
            sprite->color.c.g += 4;
            sprite->color.c.b += 4;
            break;
        }
        anim->timer = 0x28;
        anim->phase++;
        break;
    case 2:
        fade_angle = anim->angle - anim->angular_step;
        anim->angle = fade_angle;
        if (fade_angle < 0) {
            anim->angle = fade_angle + ANGLE_FULL_TURN;
        }
        if (anim->angular_step < 0x100) {
            anim->angular_step += 8;
        }
        radius = anim->radius;
        if (radius >= 0x1B) {
            anim->radius = radius - 1;
        }
        fade_level = sprite->color.c.r;
        if (fade_level >= 2U) {
            sprite->color.c.r = fade_level - 2;
            sprite->color.c.g -= 2;
            sprite->color.c.b -= 2;
        }
        if (sprite->color.c.r == 0) {
            anim->timer = 0;
            anim->phase++;
        }
        sprite->scale_x -= 0x14;
        sprite->scale_y += 0xC8;
        break;
    case 3:
        anim->timer--;
        if (anim->timer <= 0) {
            NODE_MARK_REMOVE(anim);
        }
        break;
    }
    if (sprite->flags & SPRITE_OFFSCREEN) {
        NODE_MARK_REMOVE(anim);
    }

}


/* spell.phase of the spell that protects its target from fire. */
enum FireProtectSpellPhase {
    FIRE_PROTECT_BEGIN = 0,
    FIRE_PROTECT_AT_CASTER = 1, /* stay at the caster until it lets the spell go, then aim */
    FIRE_PROTECT_FLY = 2, /* fly on, growing brighter; at a wall or without a target go to the end */
    FIRE_PROTECT_RIBBONS = 3, /* create ribbons around the target for eight ticks */
    FIRE_PROTECT_TINT_TARGET = 4, /* fade, tint the target, set the status at tick 101 */
    FIRE_PROTECT_FINISH = 8, /* wait until no part was updated, then remove */
};

/* Updates a moving effect, its particles, target color animation, and cleanup. */
void update_deawall_spell(MovingColorWork *effect_data, ObjectPosition *effect_pos, SpriteFrameState *effect_display) {
    SVECTOR origin_offset;
    EffectDirectionOffsets direction_offsets;
    ActorRecord *owner;
    ObjectNodeHeader *entity;
    s32 index;
    ObjectNodeHeader *source;
    ObjectPosition *source_position;
    ObjectPosition *copy_source;
    s32 state;
    u32 owner_bits;

    owner = effect_data->spell.caster;
    direction_offsets = transition_direction_offsets;
    state = effect_data->spell.phase;
    entity = NODE_HEADER(owner);
    source_position = entity->position;
    switch (state) {
    case FIRE_PROTECT_BEGIN:
        effect_display->color.word = COLOR_NEUTRAL;
        effect_display->scale_x = effect_display->scale_y = ONE;
        memcpy(&effect_data->sprite_data, &moving_effect_sprite_command, sizeof(moving_effect_sprite_command));
        effect_display->source = &effect_data->sprite_data;
        owner_bits = (u16)owner->creature.facing;

        attached_particles_alive = 1;
        effect_data->direction = FACING_DIRECTION(owner_bits);
        effect_data->spell.phase++;

    /* fallthrough */
    case FIRE_PROTECT_AT_CASTER:
    {
        ActorRecord *target;
        s8 timer;
        s16 timer_copy;
        s32 duration_squared;
        SpriteFrameState *record = entity->sprite;
        struct SpritePartCommand *attachment;

        attachment = get_sprite_attachment_vector(record->source, record, &origin_offset, 0);
        if (attachment == 0 && !(entity->sprite->flags & SPRITE_OFFSCREEN)) {
            break;
        }

        effect_pos->x.w.i = source_position->x.w.i;
        effect_pos->y.w.i = source_position->y.w.i;
        state = (u16)source_position->z.w.i;
        effect_pos->z.w.i = state;

        if (!(entity->sprite->flags & SPRITE_OFFSCREEN)) {
            ObjectNodeHeader *task;

            effect_pos->x.w.i += origin_offset.vx;
            effect_pos->y.w.i += origin_offset.vy;
            effect_pos->z.w.i += origin_offset.vz;
            task = NODE_HEADER(effect_data);

            if (!(effect_data->flags & MOVING_COLOR_DRAW_REGISTERED)) {
                register_node(task, project_sprite_chain);
                effect_display->tpage_abr = BLEND_ADD;
                effect_display->color.c.r = effect_display->color.c.g = effect_display->color.c.b =
                    0x14;
                effect_display->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                effect_data->flags |= MOVING_COLOR_DRAW_REGISTERED;
            }
        } else {
            ObjectNodeHeader *task;

            effect_pos->z.w.i = state - 0x40;
            task = NODE_HEADER(effect_data);

            if (!(effect_data->flags & MOVING_COLOR_DRAW_REGISTERED)) {
                register_node(task, project_sprite_chain);
                effect_display->tpage_abr = BLEND_ADD;
                effect_display->color.c.r = effect_display->color.c.g = effect_display->color.c.b =
                    0x14;
                effect_display->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                effect_data->flags |= MOVING_COLOR_DRAW_REGISTERED;
            }
        }

        if (!(*effect_data->spell.context & ACTION_SPELL_RELEASED)) {
            break;
        }

        target = owner->creature.target;
        if (target != 0) {
            ObjectPosition *target_pos;
            s32 owner_axis;
            u32 sprite_axis;
            SpriteFrameState *sprite;
            s32 delta;

            copy_source = NODE_HEADER(target)->position;
            target_pos = copy_source;
            effect_data->target_height = target_pos->z.w.i - (entity_height_offsets[target->creature.species] + 0x20);
            sprite = NODE_HEADER(owner)->sprite;
            effect_data->next_tile_x = sprite->tile_x + dir_step_x[effect_data->direction];
            effect_data->next_tile_y = sprite->tile_y + dir_step_y[effect_data->direction];

            owner_axis = owner->creature.target_tile_x;
            sprite_axis = sprite->tile_x;

            if (owner_axis != sprite_axis) {
            } else {
                owner_axis = owner->creature.target_tile_y;
                sprite_axis = sprite->tile_y;
            }
            delta = owner_axis - sprite_axis;
            delta = abs(delta);
            effect_data->flight_ticks = (delta * 2) - 1;
        } else {
            s32 height = (u16)owner->creature.ground_height;
            effect_data->flight_ticks = 0x20;
            effect_data->target_height = height - 0x50;
        }

        effect_pos->velocity_x.v = direction_offsets.entries[effect_data->direction].x << 16;
        effect_pos->velocity_y.v = direction_offsets.entries[effect_data->direction].y << 16;
        effect_pos->velocity_z.v = ((effect_data->target_height << 16) -
            effect_pos->z.v) / effect_data->flight_ticks;
        timer = effect_data->flight_ticks;

        timer_copy = timer;
        duration_squared = timer * timer_copy;
        effect_data->timer = 0;
        effect_data->spell.phase++;
        effect_data->initial_ticks = effect_data->flight_ticks;
        effect_data->ticks_squared = duration_squared;
        break;
    }

    case FIRE_PROTECT_FLY:
    {
        s32 timer_4;
        s32 remaining;
        s32 timer_3;
        s32 remaining_3;
        s32 timer_2;
        s32 remaining_2;

        for (index = 0; index < 4; index++) {
            s32 random = rand();
            ObjectNodeHeader *task;
            s32 particle_color;
            s32 particle_param;

            task = NODE_HEADER(effect_data);
            particle_color = 0x002020E0;
            random &= 0xFF;
            particle_param = random | 0x80;
            spawn_falling_attached_point(task, effect_data->direction, particle_color, particle_param, 0, 0, 0);
        }

        if (effect_data->sprite_phase == 0) {
            effect_data->sprite_phase = 1;
            effect_data->sprite_data.u0 += 0x18;
        } else {
            effect_data->sprite_phase = 0;
            effect_data->sprite_data.u0 -= 0x18;
        }

        timer_4 = effect_data->initial_ticks;
        remaining = effect_data->flight_ticks;
        timer_4 -= remaining;
        effect_display->color.c.r = (((timer_4 * timer_4) * 7) << 5) /
            effect_data->ticks_squared + 0x14;
        timer_3 = effect_data->initial_ticks;
        remaining_3 = effect_data->flight_ticks;
        timer_3 -= remaining_3;
        effect_display->color.c.g = ((timer_3 * timer_3) << 7) /
            effect_data->ticks_squared + 0x14;
        timer_2 = effect_data->initial_ticks;
        remaining_2 = effect_data->flight_ticks;
        timer_2 -= remaining_2;
        effect_display->color.c.b = ((timer_2 * timer_2) << 7) /
            effect_data->ticks_squared + 0x14;

        if (is_over_floor_gap_without_target(effect_pos->x.w.i, effect_pos->y.w.i,
                effect_pos->z.w.i, owner->creature.target) != 0) {
            effect_data->spell.phase = FIRE_PROTECT_FINISH;
            effect_data->timer = 0;
            effect_display->color.c.b = 0;
            effect_display->color.c.g = 0;
            effect_display->color.c.r = 0;
            break;
        }

        effect_data->flight_ticks--;
        if (effect_data->flight_ticks <= 0) {
            if (owner->creature.target != 0) {
                ObjectPosition *target_pos;

                effect_data->spell.phase = FIRE_PROTECT_RIBBONS;
                effect_data->timer = 0;
                copy_source = NODE_HEADER(owner->creature.target)->position;
                target_pos = copy_source;
                effect_pos->x.w.i = target_pos->x.w.i;
                effect_pos->y.w.i = target_pos->y.w.i;
                effect_pos->z.w.i = effect_data->target_height;
                play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
                break;
            }

            effect_data->spell.phase = FIRE_PROTECT_FINISH;
            effect_data->timer = 0;
            effect_display->color.c.b = 0;
            effect_display->color.c.g = 0;
            effect_display->color.c.r = 0;
            break;
        }

        effect_pos->x.v += effect_pos->velocity_x.v;
        effect_pos->y.v += effect_pos->velocity_y.v;
        effect_pos->z.v += effect_pos->velocity_z.v;
        break;
    }

    case FIRE_PROTECT_RIBBONS:
    {
        if (effect_data->sprite_phase == 0) {
            effect_data->sprite_phase = 1;
            effect_data->sprite_data.u0 += 0x18;
        } else {
            effect_data->sprite_phase = 0;
            effect_data->sprite_data.u0 -= 0x18;
        }

        source = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (source != 0) {
            u16 spawn_count;
            s32 spawn_counter;
            SpriteFrameState *spawn_display;
            RotatingFadeBody *anim;
            ObjectPosition *target_pos;
            ObjectPosition *spawn_pos;
            s32 trig;

            anim = NODE_BODY(source);
            spawn_count = effect_data->timer;
            anim->radius = 0x80;
            anim->timer = 8 - spawn_count;
            spawn_counter = effect_data->timer;
            anim->angle = spawn_counter << 9;
            copy_source = NODE_HEADER(owner->creature.target)->position;
            target_pos = copy_source;
            anim->center_x = target_pos->x.v;
            anim->center_y = target_pos->y.v;
            source->update_callback = advance_rotating_fading_effect;
            register_node(source, project_sprite_chain);

            spawn_display = source->sprite;
            spawn_display->tpage_abr = BLEND_ADD;
            spawn_display->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            spawn_pos = source->position;

            trig = rsin(anim->angle);
            spawn_pos->x.v = anim->center_x +
                (anim->radius * trig * 0x10);
            trig = rcos(anim->angle);
            spawn_pos->y.v = anim->center_y +
                (anim->radius * trig * 0x10);
            spawn_pos->z.v = effect_pos->z.v +
                (entity_height_offsets[owner->creature.target->creature.species] << 16);

            spawn_display = source->sprite;
            spawn_display->scale_x = spawn_display->scale_y = ONE;
            spawn_display->color.c.r = spawn_display->color.c.g = spawn_display->color.c.b =
                0x14;
            select_record_entry_and_value(spawn_display, ribbon_sprite_entries, 0);
        }

        effect_data->timer++;
        if (effect_data->timer == 8) {
            effect_data->spell.phase = FIRE_PROTECT_TINT_TARGET;
            effect_data->timer = 0;
        }
        break;
    }

    case FIRE_PROTECT_TINT_TARGET:
    {
        s32 fade_frame;
        SpriteFrameState *target_display;

        effect_data->timer++;
        fade_frame = effect_data->timer;
        if (fade_frame < 20) {
            effect_display->color.c.r = ((20 - effect_data->timer) * 0xE0) / 20;
            effect_display->color.c.g = ((20 - effect_data->timer) * 0x80) / 20;
            effect_display->color.c.b = ((20 - effect_data->timer) * 0x80) / 20;

            if (effect_data->sprite_phase == 0) {
                effect_data->sprite_phase = 1;
                effect_data->sprite_data.u0 += 0x18;
            } else {
                effect_data->sprite_phase = 0;
                effect_data->sprite_data.u0 -= 0x18;
            }

            for (index = 0; index < 4; index++) {
                s32 random = rand();
                ObjectNodeHeader *task;
                s32 particle_color;
                s32 particle_param;

                task = NODE_HEADER(effect_data);
                particle_color = 0x002020E0;
                random &= 0xFF;
                particle_param = random | 0x80;
                spawn_falling_attached_point(task, effect_data->direction, particle_color, particle_param, 0, 0, 0);
            }
        }

        if (effect_data->timer >= 50) {
            ActorRecord *target = owner->creature.target;

            target->creature.state_flags |= ACTOR_NO_STATUS_TINT;
            target_display = NODE_HEADER(target)->sprite;
            if (effect_data->timer >= 76) {
                target_display->color.c.b += 3;
                target_display->color.c.g += 3;
                target_display->color.c.r -= 4;
            } else {
                target_display->color.c.b -= 3;
                target_display->color.c.g -= 3;
                target_display->color.c.r += 4;
            }
        }

        if (effect_data->timer >= 101) {
            ActorRecord *target = owner->creature.target;
            target_display = NODE_HEADER(target)->sprite;

            target->creature.state_flags &= ~ACTOR_NO_STATUS_TINT;
            target_display->color.c.r = target_display->color.c.g = target_display->color.c.b =
                COLOR_NEUTRAL_LEVEL;
            try_apply_fire_protect_status(owner->creature.target, effect_data->spell.variant, owner);
            effect_data->spell.phase = FIRE_PROTECT_FINISH;
            effect_data->timer = 0x1E;
        }
        break;
    }

    case FIRE_PROTECT_FINISH:
    {
        u16 old_frame = effect_data->timer;
        s16 next_frame = old_frame + 1;

        effect_data->timer = next_frame;
        if (next_frame >= 31) {
            s32 effect_active = attached_particles_alive;
            effect_data->timer = old_frame;
            if (effect_active == 0) {
                g_dungeon_status.active_actor = 0;
                NODE_MARK_REMOVE(effect_data);
            } else {
                attached_particles_alive = 0;
            }
        }
    }

    /* fallthrough */
    default:
        break;
    }
}

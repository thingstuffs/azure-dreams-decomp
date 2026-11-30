#include "shared/dungeon_floor.h"
#include "shared/entity.h"
#include "shared/gpu_packets.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_source.h"
#include "dungeon/effect.h"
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
#include "m2c_compat.h"
#include "shared/entity_height_offsets.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/item/message.h"
#include "dungeon/system.h"
#include "sdk/memory.h"
#include "sdk/abs.h"
#include "sdk/rand.h"

void (*const dungeon_188e800_entry)(MovingColorWork *, u8 *, u8 *) = update_moving_effect_particles_and_cleanup;


const s16 transition_direction_offsets[8][2] = {{32,0},{32,32},{0,32},{-32,32},{-32,0},{-32,-32},{0,-32},{32,-32}};




#include "dungeon/effect/screen.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"




/* Applies effect 0x12 to an eligible entity and handles messages for flagged entities. */
extern s32 draw_linked_brightness_points(PointRecord *, ObjectPosition *);
extern struct SpriteAttachmentEntry *get_sprite_attachment_vector();
extern u8 D_800252FC[12];

/* Attempts status slot 0x12 with a randomized value and displays the result when the target's message
   flag is set. */
void try_apply_fire_protect_status(ActorRecord *entity, s32 effect_param, void *context)
{
    void *message_end;
    void *message_start;

    if (try_trigger_target_record_effect(entity, 1, context) == 0) {
        /*
         * BUG: set_or_clear_actor_status_slot returns a slot index (0..3), or -1 on
         * failure. Testing it as nonzero misreports slot 0 as failure and -1 as success.
         * Slot-0 success instead prints the no-effect message; rejected insertion prints success.
         * try_apply_confusion_status uses the nonnegative success test.
         */
        if ((set_or_clear_actor_status_slot(entity, STATUS_FIRE_PROTECT,
                           (s8)(get_random_scaled_value(effect_param & 0xFF) + 2)) << 16) != 0) {
            if (entity->flags14 & ACTOR_PARTY_MEMBER) {
                adjust_source_value_and_finalize(entity, &dungeon_flame_protection_gained_tail_message);
                return;
            }
        } else if (entity->flags14 & ACTOR_PARTY_MEMBER) {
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


/* Retail 8186E96C (draw_linked_brightness_points): projects each linked point and queues a brightness-scaled shaded point
 * followed by a draw-mode packet for it. */
s32 draw_linked_brightness_points(PointRecord *start_node, ObjectPosition *start_coords)
{
    GpuContext **state_ptr;
    LinkedPointScratch *scratch;
    GpuContext *render_state;
    GpuContext *final_state;
    PointPacket *packet;
    PointRecord *node;
    ObjectPosition *coords;
    ObjectNodeHeader *prev_entry;
    u32 depth_index;
    u16 coord_x;

    node = start_node;
    coords = start_coords;
    state_ptr = (GpuContext **)&g_game_work;
    render_state = *state_ptr;
    scratch = (LinkedPointScratch *)0x1F800000;

    scratch->cursor = render_state->packetCursor;
    scratch->ot = &render_state->orderTag[GPU_ORDER_DEPTH_BASE];

    for (;;) {
        coord_x = (u16)coords->x.w.i;
        packet = scratch->cursor;
        scratch->x = coord_x;
        scratch->y = (u16)coords->y.w.i;
        scratch->z = (u16)coords->z.w.i;
        scratch->cursor = packet + 1;

        depth_index = RotTransPers(scratch, &packet->data, &scratch->xy, &scratch->depth);
        scratch->index = depth_index;

        if (depth_index < 0x1E0) {
            s32 color_or_tpage;
            PointPacket *mode_packet;

            *(u32 *)&packet->r = node->color;
            color_or_tpage = packet->r * node->brightness;
            if (color_or_tpage < 0) {
                color_or_tpage += 0xFF;
            }
            packet->r = color_or_tpage >> 8;

            color_or_tpage = packet->g * node->brightness;
            if (color_or_tpage < 0) {
                color_or_tpage += 0xFF;
            }
            packet->g = color_or_tpage >> 8;

            color_or_tpage = packet->b * node->brightness;
            if (color_or_tpage < 0) {
                color_or_tpage += 0xFF;
            }
            packet->b = color_or_tpage >> 8;
            ((u8 *)packet)[3] = 2;
            packet->code = 0x6A;

            ((GpuLinkTag *)&packet->tag)->addr = ((GpuLinkTag *)&scratch->ot[scratch->index])->addr;
            scratch->ot[scratch->index] = (scratch->ot[scratch->index] & 0xFF000000) | ((u32)packet & 0x00FFFFFF);

            mode_packet = scratch->cursor;
            scratch->cursor = mode_packet + 1;
            color_or_tpage = GetTPage(0, 1, 0, 0);
            SetDrawMode(mode_packet, 0, 0, (u16)color_or_tpage, 0);

            ((GpuLinkTag *)&mode_packet->tag)->addr = ((GpuLinkTag *)&scratch->ot[scratch->index])->addr;
            scratch->ot[scratch->index] = (scratch->ot[scratch->index] & 0xFF000000) | ((u32)mode_packet & 0x00FFFFFF);
        }

        prev_entry = NODE_HEADER(node)->chain_next;
        node = NODE_BODY(prev_entry);
        if (prev_entry == 0) {
            break;
        }
        coords = prev_entry->position;
    }

    final_state = *state_ptr;
    final_state->packetCursor = scratch->cursor;
    return 0;
}




/* Raise the position toward the queried height and set flags when the countdown expires. */
void lift_attached_particle_above_terrain_and_age(PointRecord *state, ObjectPosition *position)
{
    s16 countdown;
    u16 x;
    u16 y;

    attached_particles_alive = 1;
    x = position->x.w.i;
    y = position->y.w.i;
    if (position->z.w.i <
        (s16)sample_terrain_surface_height(x, y,
                      position->z.w.i + 2)) {
        position->z.v += 0x20000 + (rand() & 0xFFF);
    }

    countdown = state->brightness - 8;
    state->brightness = countdown;
    if (countdown <= 0) {
        NODE_HEADER(state)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}


/* Retail 8186EC88 (spawn_parent_attached_effect): spawn an effect object under the parent node, placed at the parent's
 * position plus a random jitter (0..31 per axis) and the given offsets (minus half the jitter range). */
void spawn_parent_attached_effect(ObjectNodeHeader *parent, s16 field_34, s32 field_28, s16 field_52, s16 offset_x,
                   s16 offset_y, s16 offset_z) {
    ObjectNodeHeader *source_obj = parent;
    u32 saved_field_28 = field_28;
    s16 saved_field_52 = field_52;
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
    spawned = allocate_list_node(0x211, &source_obj->next);
    if (spawned != 0) {
        spawned->update_callback = lift_attached_particle_above_terrain_and_age;
        jitter_x = rand() & 0x1F;
        position_x = source_obj->position->x.w.i;
        dest_x = spawned->position;
        position_x += jitter_x;
        bias_x = offset_x - 0x10;
        position_x += bias_x;
        dest_x->x.w.i = position_x;

        jitter_y = rand() & 0x1F;
        position_y = source_obj->position->y.w.i;
        dest_y = spawned->position;
        position_y += jitter_y;
        bias_y = offset_y - 0x10;
        position_y += bias_y;
        dest_y->y.w.i = position_y;

        jitter_z = rand();
        jitter_z &= 0x1F;
        position_z = source_obj->position->z.w.i;
        fields = NODE_BODY(spawned);
        dest_z = spawned->position;
        position_z += jitter_z;
        bias_z = offset_z - 0x10;
        position_z += bias_z;
        dest_z->z.w.i = position_z;
        fields->direction = field_34;
        fields->brightness = saved_field_52;
        register_node(spawned, draw_linked_brightness_points);
        fields->color = saved_field_28;
    }
}

   /* arg1 in func_8186EDA8 */

   /* arg0 in func_8186EDA8; pointer addresses record offset 0x2 */


/* cfail-repair: tf7-phase1-cache-v3 */





typedef struct RotatingStatusPrefix { u16 flags; } RotatingStatusPrefix;

/* Updates a rotating dungeon effect through delay, contraction, fade, and completion. */
void advance_rotating_fading_effect(DungeonState *anim, ObjectPosition *position, DungeonEffect *input_effect) {
    s16 phase;
    s16 fade_angle;
    s16 shrink_angle;
    s16 radius;
    s32 radius_step;
    u16 delay_timer;
    u16 finish_timer;
    u8 fade_level;
    DungeonEffect *effect = input_effect;
    s32 first_angle = anim->angle;


    position->x.v = (s32) (anim->base0 + (anim->count * rsin((attached_particles_alive = 1,
        first_angle)) * 0x10));
    position->y.v = (s32) (anim->base1 + (anim->count * rcos(anim->angle) * 0x10));
    advance_sprite_animation_and_textures(effect);
    phase = anim->state;
    switch (phase) {
    case 0:
        delay_timer = anim->timer - 1;
        anim->timer = delay_timer;
        if ((delay_timer << 0x10) <= 0) {
            anim->state = (s16) ((u16) anim->state + 1);
        }
        break;
    case 1:
        shrink_angle = (u16) anim->angle - anim->angle2;
        anim->angle = shrink_angle;
        if (shrink_angle < 0) {
            anim->angle = (s16) (shrink_angle + 0x1000);
        }
        if ((s16) anim->angle2 < 0x7F8) {
            anim->angle2 = (u16) (anim->angle2 + 8);
        }
        radius = anim->count;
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
            anim->count = (s16) ((u16) anim->count
                - radius_step);
            effect->x1C -= 0x46;
            effect->y1E -= 0x46;
            effect->c += 4;
            effect->d += 4;
            effect->e += 4;
            break;
        }
        anim->timer = 0x28U;
        anim->state = (s16) ((u16) anim->state
            + 1);
        break;
    case 2:
        fade_angle = (u16) anim->angle - anim->angle2;
        anim->angle = fade_angle;
        if (fade_angle < 0) {
            anim->angle = (s16) (fade_angle + 0x1000);
        }
        if ((s16) anim->angle2 < 0x100) {
            anim->angle2 = (u16) (anim->angle2 + 8);
        }
        radius = anim->count;
        if (radius >= 0x1B) {
            anim->count = (s16) (radius - 1);
        }
        fade_level = effect->c;
        if (fade_level >= 2U) {
            effect->c = (u8) (fade_level - 2);
            effect->d -= 2;
            effect->e -= 2;
        }
        if (effect->c == 0) {
            anim->timer = 0U;
            anim->state = (s16) ((u16) anim->state + 1);
        }
        effect->x1C -= 0x14;
        effect->y1E += 0xC8;
        break;
    case 3:
        finish_timer = anim->timer - 1;
        anim->timer = finish_timer;
        if ((finish_timer << 0x10) <= 0) {
            ((RotatingStatusPrefix *)anim)[-1].flags = (u16) (((RotatingStatusPrefix *)anim)[-1].flags
                | 0x8000);
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
        break;
    }
    if (effect->flags14 & 0x8000) {
        ((RotatingStatusPrefix *)anim)[-1].flags = (u16) (((RotatingStatusPrefix *)anim)[-1].flags | 0x8000);
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
    return;

}


/* Updates a moving effect, its particles, target color animation, and cleanup. */
void update_moving_effect_particles_and_cleanup(MovingColorWork *effect_data, ObjectPosition *effect_pos, SpriteFrameState *effect_display) {
    s16 origin_offset[4];
    OffsetPair direction_offsets[8];
    SpriteFrameState *display = effect_display;
    ActorRecord *owner;
    void *entity;
    ObjectNodeHeader *source;
    ObjectPosition *source_position;
    u8 *copy_page;
    void *copy_source;
    void **jump_table;
    s32 state;

    owner = (ActorRecord *)effect_data->owner;
    copy_page = (u8 *)0x80020000;
    *(AggU32 *)direction_offsets = *(AggU32 *)&transition_direction_offsets;
    state = effect_data->state;
    entity = NODE_HEADER(owner);
    source_position = ((ObjectNodeHeader *)entity)->position;
    switch (state) {
    case 0:
        display->color.word = 0x00808080;
        display->scale_y = 0x1000;
        display->scale_x = 0x1000;
        copy_page = (u8 *)0x80020000;
        copy_source = D_800252FC;
        memcpy(effect_data->sprite_data.bytes, copy_source, 12);
        display->source = effect_data->sprite_data.bytes;
        {
            u32 owner_bits = (u16)owner->facing;

            attached_particles_alive = 1;
            effect_data->direction = (owner_bits >> 9) & 7;
            effect_data->state++;
        }

    case 1:
    {
        ObjectNodeHeader *owner_hdr = entity;
        SpriteFrameState *record = owner_hdr->sprite;
        void *has_origin;

        has_origin = get_sprite_attachment_vector(record->source, record, origin_offset, 0);
        if (has_origin == 0 && !(owner_hdr->sprite->flags & 0x8000)) {
            break;
        }

        effect_pos->x.unsigned_parts.integer = source_position->x.unsigned_parts.integer;
        effect_pos->y.unsigned_parts.integer = source_position->y.unsigned_parts.integer;
        state = source_position->z.unsigned_parts.integer;
        effect_pos->z.unsigned_parts.integer = state;

        if (!(owner_hdr->sprite->flags & 0x8000)) {
            effect_pos->x.unsigned_parts.integer += (u16)origin_offset[0];
            effect_pos->y.unsigned_parts.integer += (u16)origin_offset[1];
            effect_pos->z.unsigned_parts.integer += (u16)origin_offset[2];
            {
                u8 *task = (u8 *)effect_data - 0x20;

                if (!(effect_data->flags & 4)) {
                    register_node(task, project_sprite_chain);
                    display->tpage_abr = 0x20;
                    display->color.c.b = 0x14;
                    display->color.c.g = 0x14;
                    display->color.c.r = 0x14;
                    display->flags |= 0x0C;
                    effect_data->flags |= 4;
                }
            }
        } else {
            effect_pos->z.unsigned_parts.integer = (u16)(state - 0x40);
            {
                u8 *task = (u8 *)effect_data - 0x20;

                if (!(effect_data->flags & 4)) {
                    register_node(task, project_sprite_chain);
                    display->tpage_abr = 0x20;
                    display->color.c.b = 0x14;
                    display->color.c.g = 0x14;
                    display->color.c.r = 0x14;
                    display->flags |= 0x0C;
                    effect_data->flags |= 4;
                }
            }
        }

        if (!(effect_data->animation->flags & 0x80)) {
            break;
        }

        {
            u32 target = (u32)owner->target;
            if (target != 0) {
                SpriteFrameState *sprite;
                s32 delta;

                {
                    u32 table;
                    ObjectPosition *target_pos;

                    copy_source = NODE_HEADER(owner->target)->position;
                    target_pos = copy_source;
                    table = (u32)entity_height_offsets;
                    target = ((ActorRecord *)target)->species;
                    target += table;
                    table = *(u8 *)target;
                    target = (u16)target_pos->z.w.i;
                    table += 0x20;
                    target -= table;

                    table = (u32)((u8 *)dir_step_x);
                    effect_data->target_height = target;
                    target = effect_data->direction;
                    sprite = NODE_HEADER(owner)->sprite;
                    target <<= 1;
                    target += table;
                    table = sprite->tile_x;
                    target = *(u8 *)target;
                    table += target;
                    effect_data->next_tile_x = table;

                    table = (u32)((u8 *)dir_step_y);
                    target = effect_data->direction;
                    target <<= 1;
                    target += table;
                    table = sprite->tile_y;
                    target = *(u8 *)target;
                    table += target;
                    effect_data->next_tile_y = table;
                }

                {
                    s32 owner_axis = owner->target_tile_x;
                    u32 sprite_axis = sprite->tile_x;

                    if (owner_axis != sprite_axis) {
                    } else {
                        owner_axis = owner->target_tile_y;
                        sprite_axis = sprite->tile_y;
                    }
                    delta = owner_axis - sprite_axis;
                }
                delta = abs(delta);
                effect_data->flight_ticks = (delta * 2) - 1;
            } else {
                s32 height = (u16)owner->ground_height;
                effect_data->flight_ticks = 0x20;
                effect_data->target_height = height - 0x50;
            }

        }
        effect_pos->velocity_x.v = direction_offsets[effect_data->direction].x << 16;
        effect_pos->velocity_y.v = (u16)direction_offsets[effect_data->direction].y << 16;
        effect_pos->velocity_z.v = ((effect_data->target_height << 16) -
            effect_pos->z.v) / effect_data->flight_ticks;
        {
            s8 timer = effect_data->flight_ticks;
            s16 timer_copy;
            s32 duration_squared;

            timer_copy = timer;
            duration_squared = timer * timer_copy;
            effect_data->timer = 0;
            effect_data->state++;
            effect_data->initial_ticks = effect_data->flight_ticks;
            effect_data->ticks_squared = duration_squared;
        }
        break;
    }

    case 2:
    {
        for (entity = 0; (s32)entity < 4; entity = (u8 *)entity + 1) {
            {
                s32 random = rand();
                u8 *task;
                s32 particle_color;
                s32 particle_param;

                task = (u8 *)effect_data - 0x20;
                particle_color = 0x002020E0;
                random &= 0xFF;
                particle_param = random | 0x80;
                spawn_parent_attached_effect(task, effect_data->direction, particle_color, particle_param, 0, 0, 0);
            }
        }

        if (effect_data->sprite_phase == 0) {
            effect_data->sprite_phase = 1;
            effect_data->sprite_data.fields.unk_9C += 0x18;
        } else {
            effect_data->sprite_phase = 0;
            effect_data->sprite_data.fields.unk_9C -= 0x18;
        }

        {
            s32 timer = effect_data->initial_ticks;
            s32 remaining = effect_data->flight_ticks;
            timer -= remaining;
            display->color.c.r = (((timer * timer) * 7) << 5) /
                effect_data->ticks_squared + 0x14;
        }
        {
            s32 timer = effect_data->initial_ticks;
            s32 remaining = effect_data->flight_ticks;
            timer -= remaining;
            display->color.c.g = ((timer * timer) << 7) /
                effect_data->ticks_squared + 0x14;
        }
        {
            s32 timer = effect_data->initial_ticks;
            s32 remaining = effect_data->flight_ticks;
            timer -= remaining;
            display->color.c.b = ((timer * timer) << 7) /
                effect_data->ticks_squared + 0x14;
        }

        if ((check_adjacent_tile_height_clearance(effect_pos->x.unsigned_parts.integer, effect_pos->y.unsigned_parts.integer,
                effect_pos->z.w.i, owner->target) << 16) != 0) {
            effect_data->state = 8;
            effect_data->timer = 0;
            display->color.c.b = 0;
            display->color.c.g = 0;
            display->color.c.r = 0;
            break;
        }

        effect_data->flight_ticks--;
        if (effect_data->flight_ticks <= 0) {
            if (owner->target != 0) {
                ObjectPosition *target_pos;

                effect_data->state = 3;
                effect_data->timer = 0;
                copy_source = NODE_HEADER(owner->target)->position;
                target_pos = copy_source;
                effect_pos->x.unsigned_parts.integer = (u16)target_pos->x.w.i;
                effect_pos->y.unsigned_parts.integer = (u16)target_pos->y.w.i;
                effect_pos->z.unsigned_parts.integer = effect_data->target_height;
                play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
                break;
            }

            effect_data->state = 8;
            effect_data->timer = 0;
            display->color.c.b = 0;
            display->color.c.g = 0;
            display->color.c.r = 0;
            break;
        }

        effect_pos->x.v += effect_pos->velocity_x.v;
        effect_pos->y.v += effect_pos->velocity_y.v;
        effect_pos->z.v += effect_pos->velocity_z.v;
        break;
    }

    case 3:
    {
        if (effect_data->sprite_phase == 0) {
            effect_data->sprite_phase = 1;
            effect_data->sprite_data.fields.unk_9C += 0x18;
        } else {
            effect_data->sprite_phase = 0;
            effect_data->sprite_data.fields.unk_9C -= 0x18;
        }

        source = allocate_flagged_object_node(0x212);
        if (source != 0) {
            s32 trig;

            {
                DungeonState *anim;
                ObjectPosition *target_pos;
                ObjectPosition *spawn_pos;
                entity = NODE_BODY(source);
                anim = entity;
                {
                    u16 spawn_count = effect_data->timer;
                    anim->count = 0x80;
                    anim->timer = 8 - spawn_count;
                }
                {
                    s32 spawn_counter = effect_data->timer;
                    anim->angle = spawn_counter << 9;
                }
                copy_source = NODE_HEADER(owner->target)->position;
                target_pos = copy_source;
                anim->base0 = target_pos->x.v;
                anim->base1 = target_pos->y.v;
                source->update_callback = advance_rotating_fading_effect;
                register_node(source, project_sprite_chain);

                {
                    SpriteFrameState *spawn_display = source->sprite;
                    spawn_display->tpage_abr = 0x20;
                    spawn_display->flags |= 0x0C;
                }
                display = (SpriteFrameState *)source->position;
                spawn_pos = (ObjectPosition *)display;

                trig = rsin(anim->angle);
                spawn_pos->x.v = anim->base0 +
                    (anim->count * trig * 0x10);
                trig = rcos(anim->angle);
                spawn_pos->y.v = anim->base1 +
                    (anim->count * trig * 0x10);
                spawn_pos->z.v = effect_pos->z.v +
                    (entity_height_offsets[((ActorRecord *)owner->target)->species] << 16);
            }

            {
                SpriteFrameState *spawn_display = source->sprite;
                spawn_display->scale_y = 0x1000;
                spawn_display->scale_x = 0x1000;
                spawn_display->color.c.b = 0x14;
                spawn_display->color.c.g = 0x14;
                spawn_display->color.c.r = 0x14;
                select_record_entry_and_value(spawn_display, ribbon_sprite_entries, 0);
            }
        }

        effect_data->timer++;
        if (effect_data->timer == 8) {
            effect_data->state = 4;
            effect_data->timer = 0;
        }
        break;
    }

    case 4:
    {
        s32 fade_frame;
        SpriteFrameState *target_display;

        effect_data->timer++;
        fade_frame = effect_data->timer;
        if (fade_frame < 20) {
            display->color.c.r = ((20 - effect_data->timer) * 0xE0) / 20;
            display->color.c.g = ((20 - effect_data->timer) * 0x80) / 20;
            display->color.c.b = ((20 - effect_data->timer) * 0x80) / 20;

            if (effect_data->sprite_phase == 0) {
                effect_data->sprite_phase = 1;
                effect_data->sprite_data.fields.unk_9C += 0x18;
            } else {
                effect_data->sprite_phase = 0;
                effect_data->sprite_data.fields.unk_9C -= 0x18;
            }

            for (entity = 0; (s32)entity < 4; entity = (u8 *)entity + 1) {
                {
                    s32 random = rand();
                    u8 *task;
                    s32 particle_color;
                    s32 particle_param;

                    task = (u8 *)effect_data - 0x20;
                    particle_color = 0x002020E0;
                    random &= 0xFF;
                    particle_param = random | 0x80;
                    spawn_parent_attached_effect(task, effect_data->direction, particle_color, particle_param, 0, 0, 0);
                }
            }
        }

        if (effect_data->timer >= 50) {
            ActorRecord *target = owner->target;

            target->flags1C |= 0x10000000;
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
            ActorRecord *target = owner->target;
            target_display = NODE_HEADER(target)->sprite;

            target->flags1C &= 0xEFFFFFFF;
            target_display->color.c.b = 0x80;
            target_display->color.c.g = 0x80;
            target_display->color.c.r = 0x80;
            try_apply_fire_protect_status(owner->target, effect_data->variant, owner);
            effect_data->state = 8;
            effect_data->timer = 0x1E;
        }
        break;
    }

    case 8:
    {
        u16 old_frame = effect_data->timer;
        s16 next_frame = (s16)(old_frame + 1);

        effect_data->timer = next_frame;
        if (next_frame >= 31) {
            {
                s32 effect_active = attached_particles_alive;
                effect_data->timer = old_frame;
                if (effect_active == 0) {
                    g_dungeon_status.active_actor = 0;
                    ((RotatingStatusPrefix *)effect_data)[-1].flags |= NODE_REMOVE;
                    object_flag_block.flags |= OBJECT_REMOVE_PENDING;
                } else {
                    attached_particles_alive = 0;
                }
            }
        }
    }

    default:
        break;
    }
}

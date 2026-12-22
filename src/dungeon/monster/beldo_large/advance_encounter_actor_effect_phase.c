
#include "common.h"
#include "dungeon/monster/beldo_large_data.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/object_links.h"
#include "slus.h"
#include "dungeon/system.h"
#include "engine/texture.h"
#include "dungeon/item.h"
#include "dungeon/monster/beldo_large.h"
#include "sdk/libc.h"

void create_random_velocity_child_effect(); /* Unprototyped: canonical s16 parameters change this caller's argument setup; no shared prototype keeps it */
void create_offset_half_scale_spark(ObjectPosition *source_position, s32 x_offset, s32 y_offset, s32 z_offset); /* matches the definition; kept local because dungeon/effect/particle.h also prototypes create_random_velocity_child_effect, which this caller keeps unprototyped */

/* Updates the effect phases, particle bursts, movement, and directional sprite. */
/* Shrinks Beldo while emitting particles, sustains spark bursts, then turns, moves, and hides the
 * encounter sprite. */
void advance_encounter_actor_effect_phase(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite) {
    u16 distance;
    s32 burst_y;
    s16 sustain_y;
    s32 direction;
    s16 burst_x;
    s16 sustain_x;
    s32 random_bits;
    s32 count;
    s32 phase_active;
    s32 rounded_step;
    u16 width;
    u16 turn_ticks;
    s16 turned_angle;
    u16 angle;
    u8 phase;
    ActorRecord *heading;
    ActorRecord *linked_entity;
    SpriteFrameState *linked_object;
    void *shrink_source;
    void *burst_source;
    u32 common_page;
    s16 *table_page;
    u16 table_angle;
    u32 table_index;

    heading = NODE_BODY(beldo_actor_nodes);
    for (count = 1; count >= 0; count--) {
        linked_entity = dungeon_actor_ring_anchor->tail.player.familiars[count];
        if (linked_entity != NULL) {
            linked_object = NODE_HEADER(linked_entity)->sprite;
            linked_object->flags &= ~SPRITE_UPDATED_THIS_FRAME;
        }
    }
    phase = actor->action_id;
    switch (phase) {
    case 0:
    {
        s32 shrink_step;
        s32 scaled_step;
        heading->facing = get_rounded_facing_and_rounding_flag(
            sprite->tile_x, sprite->tile_y,
            reference_tile_object.tile_x, reference_tile_object.tile_y, &distance);
        actor->action_timer++;
        sprite->scale_y -= 0x14;
        width = sprite->scale_x;
        scaled_step = sprite->scale_y;
        width -= 0x14;
        scaled_step <<= 6;
        scaled_step = 0 - scaled_step;
        sprite->scale_x = width;
        if (scaled_step < 0)
            scaled_step += 0xFFF;
        rounded_step = scaled_step;
        count = 0;
        shrink_step = rounded_step >> 0xC;
        shrink_source = NODE_HEADER(actor);
        while (count < 6) {
            create_random_velocity_child_effect(shrink_source, 0xFFFFFF, 0xE, 0, 0, shrink_step);
            count += 1;
            shrink_source = NODE_HEADER(actor);
        }
        if (actor->action_timer == 1)
            play_sound_if_enabled(0xB1);
        phase_active = (actor->action_timer < 120);
        if (phase_active == 0) {
            actor->action_id++;
            actor->action_timer = 0;
        }
        break;
    }
    case 1:
    {
        s32 burst_step;
        s32 scaled_step;
        heading->facing = get_rounded_facing_and_rounding_flag(
            sprite->tile_x, sprite->tile_y,
            reference_tile_object.tile_x, reference_tile_object.tile_y, &distance);
        scaled_step = 0 - (sprite->scale_y << 6);
        if (scaled_step < 0)
            scaled_step += 0xFFF;
        count = 0;
        burst_step = scaled_step >> 0xC;
        burst_source = NODE_HEADER(actor);
        while (count < 6) {
            create_random_velocity_child_effect(burst_source, 0xFFFFFF, 0xE, 0, 0, burst_step);
            count += 1;
            burst_source = NODE_HEADER(actor);
        }
        actor->action_timer++;
        if (!((s16)actor->action_timer & 1)) {
            burst_x = (rand() & 0x1F) - 0xF;
            burst_x = (s16)(((s32)burst_x << 16) >> 16);
            burst_y = (s16)((rand() & 0x1F) - 0xF);
            create_offset_half_scale_spark(position, burst_x, burst_y, (s16)((0 - (rand() & 0x1F)) - 0xA));
        }
        if (!(actor->action_timer & 7))
            play_sound_if_enabled(0x817);
        phase_active = (actor->action_timer < 20);
        if (phase_active == 0) {
            actor->action_id++;
            actor->action_timer = 0;
        }
        break;
    }
    case 2:
        actor->action_timer++;
        if (!((s16)actor->action_timer & 7))
            play_sound_if_enabled(0x817);
        if (!(actor->action_timer & 1)) {
            random_bits = rand();
            sustain_x = (random_bits & 0x1F) - 0xF;
            sustain_x = (s16)(((s32)sustain_x << 16) >> 16);
            sustain_y = (rand() & 0x1F) - 0xF;
            sustain_y = (s16)(((s32)sustain_y << 16) >> 16);
            create_offset_half_scale_spark(position, sustain_x, sustain_y, (s16)((0 - (rand() & 0x1F)) - 0xA));
        }
        break;
    case 4:
        turn_ticks = ++actor->action_timer;
        if (((s16)turn_ticks == 3) || ((s16)turn_ticks == 6) || ((s16)turn_ticks == 9) || ((s16)turn_ticks == 0xC)) {
            angle = heading->facing;
            turned_angle = angle - 0x200;
            angle = turned_angle;
            if (turned_angle < 0)
                angle += 0x1000;
            heading->facing = angle;
        }
        if (actor->action_timer < 0xE)
            break;
        actor->action_timer = 0;
        table_page = beldo_large_direction_offsets; actor->action_id++;
        table_angle = heading->facing;
        table_index = (table_angle >> 9) & 7;
        position->velocity_x.v = table_page[table_index * 2] * 0x30000;
        table_index = ((u16)heading->facing >> 9) & 7;
        position->velocity_y.v = table_page[table_index * 2 + 1] * 0x30000;
        break;
    case 5:
        position->x.v = (s32)(position->x.v + position->velocity_x.v);
        position->y.v = (s32)(position->y.v + position->velocity_y.v);
        actor->action_timer++;
        if ((s16)actor->action_timer < 6)
            break;
        actor->action_timer = 0;
        actor->action_id++;
        break;
    case 7:
        sprite->flags |= SPRITE_HIDDEN;
        position->x.w.i = position->y.w.i = 1;
        break;
    default:
        break;
    }
    if (beldo_actor_nodes != 0) {
        s16 sprite_direction;
        s32 old_direction;
        common_page = (u32)(s32)g_game_work.view.camera_rotation.parts.viewAngle;
        direction = (((s32)common_page + heading->facing + 0x100) >> 9) & 7;
        old_direction = actor->sprite_direction;
        sprite_direction = direction;
        if (old_direction != sprite_direction) {
            u8 *facing_frames = sprite->frameTable;
            select_indirect_table_entry(sprite, facing_frames[sprite_direction], sprite->frame_index);
            actor->sprite_direction = direction;
        }
        advance_sprite_animation_and_textures(sprite);
    }
}

#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/actor_status_ids.h"
/* Directional item effects, moving sprite copies, and target completion messages. */
#include "common.h"
#include "dungeon/system/random.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "dungeon/item/message.h"
#include "dungeon/effect/sprite/shaded_effect_update_flag.h"
#include "engine/node.h"
#include "slus.h"
#include "dungeon/item.h"
#include "dungeon/system.h"
#include "shared/dir_step.h"
/* Selector-image function at DUNGEON file [0x1943DD0, 0x1944338), true 0x800255D0
 * (rowbase img_1942998_80024198 delta 0x7E6E1800 continued).  Five-state handler:
 * spawn a directional effect object, follow it, then print the result message and
 * finish.  Reconstruction (v8); the message
 * builder uses the engine's cursor idiom (message_end / message_start, as in
 * src/dungeon/item/apply_genus_change_item.c and func_800940E4.c).  Evidence:
 * docs/evidence/r121_rem_opus.md. */
extern s16 set_or_clear_actor_status_slot(void *, s8, s8);
typedef struct { s32 w[12]; } Packet48;
typedef struct { s16 x; u16 y; } DirectionPair;
typedef struct { DirectionPair v[8]; } DirectionTable;
extern DirectionTable resolved_item_direction_table;
#include "shared/dungeon_floor.h"
#include "shared/gpu_packets.h"
#include "shared/sprite_source.h"

#include "shared/object_flags.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/effect/sprite/directional_entries.h"
#include "dungeon/effect/sprite/project_and_queue_shaded_quad.h"

enum ResolvedEffectPhase {
    RESOLVED_EFFECT_INIT = 0,
    RESOLVED_EFFECT_FOLLOW_OWNER = 1,
    RESOLVED_EFFECT_SPAWN_COPY = 2,
    RESOLVED_EFFECT_FOLLOW_COPY = 3,
    RESOLVED_EFFECT_WAIT_SPRITES = 4,
};

/* Creates and follows a directional sprite copy, sets target status slot 29, and displays its
   completion message. */
void process_resolved_item_value(ResolvedItemEffect *effect_state, ObjectPosition *motion, SpriteFrameState *sprite) {
    DirectionTable directions;
    s16 phase;
    s32 done_flag;
    u16 direction;
    s32 source_packet_end;
    u16 next_frame;
    u16 frame;
    ResolvedItemProjectile *spawn_state;
    SpriteFrameState *owner_sprite;
    ObjectPosition *owner_motion;
    SpriteFrameState *spawn_sprite;
    ActorRecord *owner;
    SpriteFrameState *source_sprite;
    ObjectNodeHeader *owner_header;
    ObjectNodeHeader *spawned;
    ObjectPosition *spawn_motion;
    ObjectPosition *follow_motion;
    void *packet_source;
    void *packet_destination;

    owner = effect_state->owner;
    directions = resolved_item_direction_table;
    phase = effect_state->phase;
    owner_header = NODE_HEADER(owner);
    owner_motion = (owner_header->position);
    source_sprite = (owner_header->sprite);
    switch (phase) {
    case RESOLVED_EFFECT_INIT:
        (sprite->color.word) = 0x808080;
        (sprite->scale_y) = 0x1000;
        (sprite->scale_x) = 0x1000;
        select_record_entry_and_value(sprite, ((u32)directional_sprite_entries), 0);
        direction = (owner->facing);
        shaded_effect_update_flag = 1;
        effect_state->direction = (direction >> 9) & 7;
        effect_state->phase = (s16) ((u16) effect_state->phase + 1);
        /* fallthrough */
    case RESOLVED_EFFECT_FOLLOW_OWNER:
        motion->x.w.i = owner_motion->x.w.i;
        motion->y.w.i = owner_motion->y.w.i;
        motion->z.w.i = owner_motion->z.w.i;
        if (*effect_state->animation_flags & 0x80) {
            effect_state->frame = 0U;
            effect_state->phase = (u16) effect_state->phase + 1;
            return;
        }
    default:
        return;
    case RESOLVED_EFFECT_SPAWN_COPY:
        spawned = allocate_list_node(0x112, &scene_object_list_anchor.next);
        if (spawned != 0) {
            spawn_state = NODE_BODY(spawned);
            (spawn_state->velocity_x) = (s32) (directions.v[effect_state->direction].x << 0x10);
            (spawn_state->velocity_y) = (s32) (directions.v[effect_state->direction].y << 0x10);
            (spawn_state->phase) = 0;
            (spawn_state->owner) = owner;
            (spawn_state->target) = owner->target;
            (spawn_state->controller) = effect_state;
            (spawn_state->kind) = effect_state->kind;
            spawn_state->direction = effect_state->direction;
            owner_sprite = NODE_HEADER(owner)->sprite;
            effect_state->tile_x = (s8) ((owner_sprite->tile_x) + dir_step_x[effect_state->direction]);
            effect_state->tile_y = (s8) ((owner_sprite->tile_y) + dir_step_y[effect_state->direction]);
            if ((owner->target) != 0) {
                (spawn_state->target_x) = (s8) (owner->target_tile_x);
                (spawn_state->target_y) = (s8) (owner->target_tile_y);
                (spawn_state->origin_x) = (s16) (owner_sprite->tile_x);
                (spawn_state->origin_y) = (s16) (owner_sprite->tile_y);
                (spawn_state->has_target) = 1;
                (spawn_state->phase_timer) = 0;
                set_or_clear_actor_status_slot((owner->target), STATUS_DAMAGE_GUARD, (s8) ((effect_state->kind >> 2) + 3 + (generate_random_value() & 3)));
                packet_source = source_sprite;
            } else {
                (spawn_state->range) = 0x20;
                (spawn_state->phase_timer) = 0;
                (spawn_state->has_target) = 0;
                packet_source = source_sprite;
            }
            source_packet_end = packet_source + 0x30;
            effect_state->complete = 0;
            spawn_sprite = (spawned->sprite);
            packet_destination = spawn_sprite;
            spawn_sprite->color.c.b = 0x80;
            spawn_sprite->color.c.g = 0x80;
            spawn_sprite->color.c.r = 0x80;
            spawn_sprite->scale_y = 0x1000;
            spawn_sprite->scale_x = 0x1000;
            *(Packet48 *)spawn_sprite = *(Packet48 *)source_sprite;
            spawn_sprite->tpage_abr = 0x20;
            spawn_sprite->flags = (u16) (spawn_sprite->flags | 0xC);
            (spawned->update_callback) = ((u32)D_80024E5C);
            register_node(spawned, ((u32)project_sprite_chain));
            spawn_sprite->frameTable = directional_projectile_frame_indices;
            select_sprite_entry(spawn_sprite, directional_projectile_frame_indices[(((s32) (g_game_work.view.camera_rotation.parts.viewAngle + (s16) (owner->facing) + 0x100) >> 9) & 7)], 0);
            spawn_motion = (spawned->position);
            spawn_motion->x.v = motion->x.v;
            spawn_motion->y.v = motion->y.v;
            spawn_motion->z.v = motion->z.v;
            effect_state->spawned = spawned;
            effect_state->motion = spawn_motion;
            effect_state->value = 0x63;
        }
        effect_state->phase = (s16) ((u16) effect_state->phase + 1);
        return;
    case RESOLVED_EFFECT_FOLLOW_COPY:
        if (effect_state->value == 0x63) {
            spawned = effect_state->spawned;
            follow_motion = effect_state->motion;
            if ((spawned->flags) & 0x8000) {
                effect_state->value = 0;
            } else {
                motion->x.v = follow_motion->x.v;
                motion->y.v = follow_motion->y.v;
                motion->z.v = follow_motion->z.v;
            }
        }
        if (effect_state->complete != 0) {
            effect_state->frame = 0U;
            effect_state->phase = (s16) ((u16) effect_state->phase + 1);
            if ((owner->target) != 0) {
                {
                    u8 *message_end;
                    u8 *message_start;

                    message_end = get_unused_text_buffer();
                    message_start = message_end;
                    message_end = append_entity_display_text((owner->target), message_end);
                    message_end = expand_text_control_codes(((u32)D_80024024), message_end);
                    clear_byte_and_advance(message_end);
                    display_text_with_fullwidth_adjustment((s8 *)message_start);
                }
                return;
            }
        }
        break;
    case RESOLVED_EFFECT_WAIT_SPRITES:
        frame = effect_state->frame;
        next_frame = frame + 1;
        effect_state->frame = next_frame;
        if ((s16) next_frame >= 0xB) {
            done_flag = shaded_effect_update_flag;
            effect_state->frame = frame;
            if (done_flag == 0) {
                g_dungeon_status.active_actor = 0;
                NODE_HEADER(effect_state)->flags |= NODE_REMOVE;
                object_flag_block.flags |= OBJECT_REMOVE_PENDING;
                return;
            }
            shaded_effect_update_flag = 0;
        }
        break;
    }
}

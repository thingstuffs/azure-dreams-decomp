#include "dungeon/actor/actor_page.h"
#include "dungeon/level/unlink_entity_node_api.h"
#include "shared/game_state.h"
#include "shared/entity.h"
#include "shared/object_node_flags.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/object_flags.h"
#include "m2c_compat.h"
#include "shared/dungeon_moving_views.h"
#include "shared/object_links.h"
#include "engine/node.h"
#include "dungeon/item.h"
#include "dungeon/item/return_magic_sprite_data.h"
#include "dungeon/system.h"
#include "engine/entity.h"
#include "dungeon/effect/oriented_mesh_quads_g00367.h"
#include "dungeon/player/object.h"
struct EntityLinkNode;

#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"

void draw_transformed_sprite_with_clip_rect(void *sprite, void *clip_rect, void *screen_pos, s32 clear_bg, s16 draw_flags);
void * create_five_point_effect(u8, u8, s16, void *, s32, s32, void *); /* Unprototyped: uses the value as a pointer where the definition has an integer (or the reverse) */
#include "dungeon/effect/tracked_sprite.h"
extern s32 return_magic_begin_address(void);
#include "dungeon/data.h"

typedef struct {
    s32 clip_origin_xy;
    s32 clip_extent_wh;
    s16 screen_x;
    s16 screen_y;
} StackArgs;

enum ReturnSacrificeState {
    RETURN_SACRIFICE_INIT = 0,
    RETURN_SACRIFICE_FADE_OUT = 1,
    RETURN_SACRIFICE_RELEASE_ACTOR = 2,
    RETURN_SACRIFICE_PLAYER_EFFECT = 3,
    RETURN_SACRIFICE_ACTOR_EFFECT = 16,
    RETURN_SACRIFICE_WAIT_EFFECT = 17,
};

/* Advance the object effect through fading, tile cleanup, and completion. */
void update_return_magic_sacrifice(ReturnMagicEffectBody *effect, ObjectPosition *motion, SpriteFrameState *sprite) {
    StackArgs effect_args;
    s32 object_slot;
    s32 release_flags;
    s32 tile_flags;
    s16 fade_ticks;
    s16 wait_ticks;
    s32 state;
    DungeonObjectFlagPage *flags_page;
    void *linked_object;
    s32 effect_param;
    s32 effect_flags;
    ActorRecord *marked_object;
    s32 faded_shade;
    u16 vertex_x;
    u16 vertex_y;
    u16 vertex_z;
    u8 shade;
    SpriteFrameState *object_coords;
    ObjectNodeHeader *object_base;
    ActorRecord *source_object;

    ObjectPosition *object_vertices;
    ActorRecord *finished_object;
    ActorRecord *release_object;
    u32 release_y;
    s32 release_status;
    s32 release_x;
    ActorRecord *expired_object;
    u32 expired_y;
    s32 expired_status;
    s32 expired_x;
    ObjectNodeHeader *final_object;
    u16 final_flags;
    ActorRecord *effect_object;
    GameState *slots_page;

    state = effect->phase;
    switch (state) {
    case RETURN_SACRIFICE_INIT:
        if (!(effect->actor->flags14 & 0x4000)) {
            effect->phase = RETURN_SACRIFICE_ACTOR_EFFECT;
            return;
        }
        effect_args.clip_origin_xy = 0x01800340;
        effect_args.clip_extent_wh = 0x400040;
        effect_args.screen_x = 0x360;
        effect_args.screen_y = 0x1B8;
        draw_transformed_sprite_with_clip_rect(effect->actor, &effect_args.clip_origin_xy, &effect_args.screen_x, 1, 2);
        object_base = NODE_HEADER(effect->actor);
        unlink_node(object_base);
        retire_tracked_effect_by_id(object_base);
        object_vertices = object_base->position;
        vertex_x = (u16)object_vertices->x.w.i;
        motion->x.w.i = vertex_x;
        motion->velocity_x.w.i = vertex_x;
        vertex_y = (u16)object_vertices->y.w.i;
        motion->y.w.i = vertex_y;
        motion->velocity_y.w.i = vertex_y;
        vertex_z = (u16)object_vertices->z.w.i;
        motion->z.w.i = vertex_z;
        motion->velocity_z.w.i = vertex_z;
        register_node(NODE_HEADER(effect), draw_linked_oriented_mesh_quads);
        sprite->tpage_abr = 0x20;
        sprite->source = return_magic_sprite_data;
        sprite->color.word = 0x808080;
        sprite->scale_y = 0x1000;
        sprite->scale_x = 0x1000;
        sprite->flags = (u16) (sprite->flags | 0xC);
        effect->ticks_left = 0x10;
        play_sound_if_enabled(1);
        effect->phase = (s16) ((u16) effect->phase + 1);
    case RETURN_SACRIFICE_FADE_OUT:
        shade = (u8) sprite->color.word;
        faded_shade = shade - ((s32) shade / (s16) effect->ticks_left);
        sprite->color.c.r = faded_shade;
        sprite->color.c.b = faded_shade;
        sprite->color.c.g = faded_shade;
        fade_ticks = (u16) effect->ticks_left - 1;
        effect->ticks_left = fade_ticks;
        if ((fade_ticks << 0x10) > 0) {
            return;
        }
        effect->phase = (u16) effect->phase + 1;
        return;
    case RETURN_SACRIFICE_RELEASE_ACTOR:
        linked_object = detach_record_and_update_slot_state(effect->actor);
        if (linked_object != 0) {
            object_slot = release_entity_slot_and_update_flags(linked_object, 0);
            if (object_slot < 0x40) {
                slots_page = GAME_STATE;
                slots_page->town_monsters[object_slot].pad0[0x13] = 0;
                ((s32 *)GAME_STATE->town_monster_entries)[object_slot] = 0;
            }
        }
        if ((get_entity_effect_value(effect->actor, STATUS_NO_TILE_OCCUPANCY) << 0x10) == 0) {
            release_object = effect->actor;
            release_status = release_object->flags1C;
            object_coords = NODE_HEADER(release_object)->sprite;
            release_status &= 0x2000;
            release_x = object_coords->tile_x;
            release_y = object_coords->tile_y;
            release_flags = 0x3000;
            if (release_status) {
                release_flags = 0x300;
            }
            update_map_cell_flags_with_item_limit(release_x, release_y, release_flags);
        }
        unlink_entity_node((struct EntityLinkNode *)effect->actor);
        adjust_source_value_and_finalize(effect->actor, return_magic_sacrifice_message);
        effect->phase = (u16) effect->phase + 1;
        return;
    case RETURN_SACRIFICE_PLAYER_EFFECT:
    {

        object_coords = &reference_tile_object;
        effect_object = dungeon_actor_ring_anchor;
        return_magic_effect_object = effect_object;
        if (create_five_point_effect(object_coords->tile_x, object_coords->tile_y,
            effect_object->ground_height, return_effect_sprite_source, 0x2800, 0x208020, &return_magic_begin_address) == 0) {
            return;
        }
        /* BYTES: The shared flag word of the object flag block is reached through the page base; naming it as the flag block member changes the compiled unit. */
        flags_page = (DungeonObjectFlagPage *)0x80080000;
        marked_object = effect->actor;
        NODE_HEADER(marked_object)->flags = (u16) (NODE_HEADER(marked_object)->flags
            | NODE_REMOVE);
        effect_flags = flags_page->objects.flags;
        effect_flags |= 0x8000;
        flags_page->objects.flags = effect_flags;
        NODE_HEADER(effect)->flags |= 0x8000;
        flags_page->objects.flags = effect_flags;
        return;
    }
    case RETURN_SACRIFICE_ACTOR_EFFECT:
        source_object = effect->actor;
        object_coords = (NODE_HEADER(source_object)->sprite);
        effect_object = source_object;
        effect_param = effect_object->ground_height;
        return_magic_effect_object = effect_object;
        if (create_five_point_effect(object_coords->tile_x, object_coords->tile_y,
            effect_param, return_effect_sprite_source, 0x2800, 0x208020, &create_and_store_pending_actor_fade) == 0) {
            return;
        }
        effect->ticks_left = 0x3C;
        effect->phase = (u16) effect->phase + 1;
        return;
    case RETURN_SACRIFICE_WAIT_EFFECT:
        wait_ticks = (u16) effect->ticks_left - 1;
        effect->ticks_left = wait_ticks;
        if ((wait_ticks << 0x10) > 0) {
            return;
        }
        detach_record_and_update_slot_state(effect->actor);
        if ((get_entity_effect_value(effect->actor, STATUS_NO_TILE_OCCUPANCY) << 0x10) != 0) {
            unlink_entity_node((struct EntityLinkNode *)effect->actor);
            finished_object = effect->actor;
            /* BYTES: The node's flag halfword is updated through the two bytes before the body pointer. The node header member form changes the generated code. */
            (*(u16 *)((u8 *)finished_object + -2)) = (u16) (NODE_HEADER(finished_object)->flags | NODE_REMOVE);
            final_object = return_magic_fade_object;
            /* BYTES: The shared flag word of the object flag block is reached through the page base; naming it as the flag block member changes the compiled unit. */
            flags_page = (DungeonObjectFlagPage *)0x80080000;
            effect_flags = flags_page->objects.flags;
        } else {
            expired_object = effect->actor;
            expired_status = expired_object->flags1C;
            object_coords = NODE_HEADER(expired_object)->sprite;
            expired_status &= 0x2000;
            expired_x = object_coords->tile_x;
            expired_y = object_coords->tile_y;
            tile_flags = 0x3000;
            if (expired_status) {
                tile_flags = 0x300;
            }
            update_map_cell_flags_with_item_limit(expired_x, expired_y, tile_flags);
            unlink_entity_node((struct EntityLinkNode *)effect->actor);
            finished_object = effect->actor;
            /* BYTES: The node's flag halfword is updated through the two bytes before the body pointer. The node header member form changes the generated code. */
            (*(u16 *)((u8 *)finished_object + -2)) = (u16) (NODE_HEADER(finished_object)->flags | NODE_REMOVE);
            final_object = return_magic_fade_object;
            /* BYTES: The shared flag word of the object flag block is reached through the page base; naming it as the flag block member changes the compiled unit. */
            flags_page = (DungeonObjectFlagPage *)0x80080000;
            effect_flags = flags_page->objects.flags;
        }
        ;
        final_flags = final_object->flags;
        effect_flags |= 0x8000;
        flags_page->objects.flags = effect_flags;
        final_object->flags = (u16)(final_flags | 0x8000);
        NODE_HEADER(effect)->flags |= 0x8000;
        flags_page->objects.flags = effect_flags;
        return;
    default:
        return;
    }
}

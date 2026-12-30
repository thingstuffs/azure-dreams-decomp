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
#include "shared/dungeon_moving_views.h"
#include "shared/object_links.h"
#include "engine/node.h"
#include "dungeon/item.h"
#include "dungeon/item/return_magic_sprite_data.h"
#include "dungeon/system.h"
#include "engine/entity.h"
#include "dungeon/effect/oriented_mesh_quads.h"
#include "dungeon/player/object.h"

#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"

#include "dungeon/effect/screen.h"
#include "dungeon/effect/tracked_sprite.h"
#include "dungeon/data.h"
#include "shared/actor_status_flags.h"
#include "dungeon/effect/screen.h"
#include "dungeon/level/map_cell_flags.h"
#include "shared/audio_commands.h"

enum ReturnSacrificeState {
    RETURN_SACRIFICE_INIT = 0,
    RETURN_SACRIFICE_FADE_OUT = 1,
    RETURN_SACRIFICE_RELEASE_ACTOR = 2,
    RETURN_SACRIFICE_PLAYER_EFFECT = 3,
    RETURN_SACRIFICE_ACTOR_EFFECT = 16,
    RETURN_SACRIFICE_WAIT_EFFECT = 17,
};

static __inline__ void release_sacrifice_tile(SpriteFrameState *coords, u32 state_flags) {
    s32 x = coords->tile_x;
    s32 y = coords->tile_y;
    s32 mask = TILE_OTHER_SIDE_COUNT_MASK;

    if (state_flags & ACTOR_PLAYER_SIDE) {
        mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    update_map_cell_flags_with_item_limit(x, y, mask);
}

/* Advance the object effect through fading, tile cleanup, and completion. */
void update_return_magic_sacrifice(ReturnMagicEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    ReturnMagicClipDraw effect_args;
    s32 town_slot;
    DungeonItemEntry *familiar_item;
    s32 ground_height;
    s32 faded_shade;
    u16 actor_x;
    u16 actor_y;
    u16 actor_z;
    u8 shade;
    SpriteFrameState *tile_sprite;
    ObjectNodeHeader *object_base;

    ObjectPosition *actor_position;
    u16 fade_flags;
    ActorRecord *effect_source_actor;
    s32 player_list_flags;
    s32 actor_list_flags;

    switch (effect->phase) {
    case RETURN_SACRIFICE_INIT:
        if (!(effect->actor->creature.property_flags & ACTOR_PARTY_MEMBER)) {
            effect->phase = RETURN_SACRIFICE_ACTOR_EFFECT;
            return;
        }
        effect_args.clip.words[0] = RECT_WORD(832, 384);
        effect_args.clip.words[1] = RECT_WORD(64, 64);
        effect_args.screen_x = 864;
        effect_args.screen_y = 440;
        draw_transformed_sprite_with_clip_rect(effect->actor, &effect_args.clip, &effect_args.screen_x,
                                               CLIP_CLEAR_BACKGROUND, CLIP_PAIRED_PRIORITY);
        object_base = NODE_HEADER(effect->actor);
        unlink_node(object_base);
        retire_first_tracked_effect_by_owner(object_base);
        actor_position = object_base->position;
        actor_x = actor_position->x.w.i;
        position->x.w.i = actor_x;
        position->velocity_x.w.i = actor_x;
        actor_y = actor_position->y.w.i;
        position->y.w.i = actor_y;
        position->velocity_y.w.i = actor_y;
        actor_z = actor_position->z.w.i;
        position->z.w.i = actor_z;
        position->velocity_z.w.i = actor_z;
        register_node(NODE_HEADER(effect), draw_linked_oriented_mesh_quads);
        sprite->tpage_abr = BLEND_ADD;
        sprite->source = return_magic_sprite_data;
        sprite->color.word = COLOR_NEUTRAL;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        effect->ticks_left = 16;
        play_sound_if_enabled(AUDIO_SET_MONO);
        effect->phase++;
    /* fallthrough */
    case RETURN_SACRIFICE_FADE_OUT:
        shade = sprite->color.c.r;
        faded_shade = shade - (shade / effect->ticks_left);
        sprite->color.c.r = faded_shade;
        sprite->color.c.b = faded_shade;
        sprite->color.c.g = faded_shade;
        effect->ticks_left--;
        if (effect->ticks_left > 0) {
            return;
        }
        effect->phase++;
        return;
    case RETURN_SACRIFICE_RELEASE_ACTOR:
        familiar_item = detach_record_and_update_slot_state(effect->actor);
        if (familiar_item != NULL) {
            town_slot = release_familiar_and_clear_item(familiar_item, RELEASE_SLOT_SKIP_DETACH);
            if (town_slot < TOWN_MONSTER_COUNT) {
                GAME_STATE->town_monsters[town_slot].species = TOWN_SLOT_EMPTY_SPECIES;
                CLEAR_ITEM_ENTRY(&GAME_STATE->town_monster_entries[town_slot]);
            }
        }
        if (get_entity_effect_value(&effect->actor->creature, STATUS_NO_TILE_OCCUPANCY) == 0) {
            u32 state_flags = effect->actor->creature.state_flags;
            tile_sprite = NODE_HEADER(effect->actor)->sprite;
            release_sacrifice_tile(tile_sprite, state_flags);
        }
        unlink_entity_node(effect->actor);
        display_message_after_actor_name(effect->actor, return_magic_sacrifice_message);
        effect->phase++;
        return;
    case RETURN_SACRIFICE_PLAYER_EFFECT:
        tile_sprite = &reference_tile_object;
        effect_source_actor = &dungeon_player_actor->actor;
        return_magic_effect_object = effect_source_actor;
        if (create_five_point_effect(tile_sprite->tile_x, tile_sprite->tile_y,
                                     effect_source_actor->creature.ground_height, return_effect_sprite_source, 0x2800,
                                     RETURN_EFFECT_COLOR, &begin_return_magic_for_player_and_familiars) == NULL) {
            return;
        }
        NODE_HEADER(effect->actor)->flags |= NODE_REMOVE;
        /* BYTES: the word is read once and stored for each node; NODE_MARK_REMOVE reads it again. */
        player_list_flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
        object_flag_block.flags = player_list_flags;
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags = player_list_flags;
        return;
    case RETURN_SACRIFICE_ACTOR_EFFECT:
        tile_sprite = NODE_HEADER(effect->actor)->sprite;
        effect_source_actor = effect->actor;
        ground_height = effect_source_actor->creature.ground_height;
        return_magic_effect_object = effect_source_actor;
        if (create_five_point_effect(tile_sprite->tile_x, tile_sprite->tile_y, ground_height,
                                     return_effect_sprite_source, 0x2800, RETURN_EFFECT_COLOR,
                                     &create_and_store_pending_actor_fade) == NULL) {
            return;
        }
        effect->ticks_left = 60;
        effect->phase++;
        return;
    case RETURN_SACRIFICE_WAIT_EFFECT:
        effect->ticks_left--;
        if (effect->ticks_left > 0) {
            return;
        }
        detach_record_and_update_slot_state(effect->actor);
        if (get_entity_effect_value(&effect->actor->creature, STATUS_NO_TILE_OCCUPANCY) == 0) {
            u32 state_flags = effect->actor->creature.state_flags;
            tile_sprite = NODE_HEADER(effect->actor)->sprite;
            release_sacrifice_tile(tile_sprite, state_flags);
        }
        unlink_entity_node(effect->actor);
        NODE_HEADER(effect->actor)->flags |= NODE_REMOVE;
        /* BYTES: the word is read once, and stored before the mark of the picture; NODE_MARK_REMOVE differs. */
        fade_flags = return_magic_fade_object->flags | NODE_REMOVE;
        actor_list_flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
        object_flag_block.flags = actor_list_flags;
        return_magic_fade_object->flags = fade_flags;
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags = actor_list_flags;
        return;
    default:
        return;
    }
}

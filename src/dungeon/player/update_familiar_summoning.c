#include "engine/resource.h"
#include "shared/actor_status_ids.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/dungeon_actor_callbacks.h"
#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "dungeon/item/monster_resource_slots_g00325.h"
#include "shared/slus_cd_callback.h"
#include "shared/slus_callbacks.h"
#include "dungeon/menu/state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/player/state.h"
#include "engine/graphics.h"
#include "dungeon/player.h"
#include "dungeon/player/input.h"
#include "dungeon/level.h"
#include "slus.h"
#include "dungeon/item.h"
#include "engine/entity.h"
#include "engine/texture.h"
#include "dungeon/system.h"
#include "dungeon/data.h"
#include "dungeon/actor/entity_resource_read_complete.h"
#include "dungeon/player/familiar_record.h"
#include "shared/actor_status_flags.h"
#include "dungeon/player/action_handlers_data.h"
#include "engine/cd_commands.h"


/* Summons a familiar from the bag for a return or free request: loads and creates it, poses, then asks for its
 * removal and ends the turn. */
void update_familiar_summoning(ActorRecord *body, ObjectPosition *position, SpriteFrameState *animation, ActorRecord *actor) {

    u8 *animation_table;
    void *load_slot;
    void *spawn_slot;
    u32 familiar_state_flags;
    u16 hold_ticks;
    u16 sprite_flags;
    DungeonItemEntry *item;
    u32 state;
    u32 previous_state;
    ActorRecord *familiar;
    SpriteFrameState *familiar_sprite;
    ObjectPosition *familiar_position;

    state = body->action_phase;
    item = selected_item_record_alias.subject.item;
    switch (state) {
    case SUMMON_BEGIN:
        if (!(animation->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        animation->frameTable = familiar_save_restore_frames;
        set_sprite_animation_frame(animation, familiar_save_restore_frames[VIEW_DIRECTION(actor->creature.facing)], 0, PLAYER_SPRITE_SLOT);
        animation->flags |= SPRITE_UPLOAD_ALWAYS;
        create_familiar_deployment_effect_with_owner_state(body, position, animation);
        create_familiar_deployment_overlay(body, position, animation);
        previous_state = body->action_phase;
        body->action_phase = previous_state + 1;
        return;
    case SUMMON_REQUEST:
        load_slot = find_or_retain_sprite_resource_slot(item->subtype, MONSTER_SLOT_SUMMONED);
        if (load_slot == 0) {
            previous_state = body->action_phase;
            body->action_phase = previous_state + 1;
            return;
        }
        loaded_entity_sprite_resource = queue_cd_resource(item->subtype);
        load_monster_code_module(item->subtype, load_slot, MONSTER_MODULE_QUEUE);
        entity_resource_read_complete = 0;
        Control_CD(CD_QUEUE_CALLBACK, set_byte_one, &entity_resource_read_complete);
        previous_state = body->action_phase;
        body->action_phase = previous_state + 1;
        return;
    case SUMMON_UPLOAD:
        if (entity_resource_read_complete == 0) {
            return;
        }
        upload_resource_queue_tiles(state);
        previous_state = body->action_phase;
        body->action_phase = previous_state + 1;
        return;
    case SUMMON_CREATE:
        spawn_slot = find_or_retain_sprite_resource_slot(item->subtype, MONSTER_SLOT_SUMMONED);
        if (spawn_slot == 0) {
            return;
        }
        map_familiar_spawn_variant_code(selected_item_record_alias.subject.item);
        familiar = load_monster_code_module(item->subtype, spawn_slot,
                                          MONSTER_MODULE_WAIT)(MONSTER_SPAWN_HELPER | MONSTER_SPAWN_READY,
            actor->creature.target_tile_x, actor->creature.target_tile_y,
            actor->creature.ground_height - 0x20);
        if (familiar != 0) {
            actor->creature.target = familiar;
            familiar_record_slots[item->flags & FAMILIAR_RECORD_MASK] = familiar;
            familiar_sprite = NODE_HEADER(familiar)->sprite;
            familiar_sprite->scale_x = familiar_sprite->scale_y = ONE / 2;
            familiar_position = NODE_HEADER(familiar)->position;
            familiar_position->x.w.i = position->x.w.i;
            familiar_position->y.w.i = position->y.w.i;
            familiar_position->z.w.i = position->z.w.i - 0x10;
            init_monster_from_stats(familiar, familiar->creature.species);
            apply_actor_template_and_class(familiar, familiar->creature.species, item);
            familiar_state_flags = familiar->creature.state_flags;
            familiar_state_flags |= ACTOR_ARRIVE_PENDING;
            familiar_state_flags |= ACTOR_PLAYER_AWARE;
            familiar->creature.state_flags = familiar_state_flags;
            replay_actor_status_slots(familiar);
            play_sound_if_enabled(AUDIO_FAMILIAR_MAGIC);
            end_actor_status_effects(familiar, STATUS_BLIND);
            end_actor_status_effects(familiar, STATUS_SLEEP);
            if (familiar->creature.mp == 0) {
                familiar->creature.mp = 1;
            }
        }
        hold_ticks = 0x10;
        body->action_timer = hold_ticks; body->action_phase++;
        return;
    case SUMMON_HOLD:
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }
        animation->frameTable = familiar_save_frames;
        set_sprite_animation_frame(animation, familiar_save_frames[VIEW_DIRECTION(actor->creature.facing)], 0,
                                   PLAYER_SPRITE_SLOT);
        previous_state = body->action_phase;
        body->action_phase = previous_state + 1;
        return;
    case SUMMON_END_POSE:
        sprite_flags = animation->flags;
        if (!(sprite_flags & SPRITE_ANIM_DONE)) {
            return;
        }
        animation_table = player_wait_frames;
        animation->flags = sprite_flags & ~SPRITE_UPLOAD_ALWAYS;
set_animation:
        animation->frameTable = animation_table;
        set_sprite_animation_frame(animation, animation_table[VIEW_DIRECTION(actor->creature.facing)], 0,
                                   PLAYER_SPRITE_SLOT);
advance_state:
        previous_state = body->action_phase;
store_next_state:
        body->action_phase = previous_state + 1;
        return;
    case SUMMON_FINISH:
        if (actor->creature.target->creature.property_flags & ACTOR_MOTION_HELD) {
            return;
        }
        try_begin_familiar_removal(body, position, animation, item);
        body->action_callback.player_handler = handle_player_input;
        advance_party_turn_fractions(actor->creature.next_actor_header);
        advance_non_party_turn_fractions(actor->creature.next_actor_header);
        g_dungeon_status.flags |= TURN_ACTORS_DUE | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
        return;
    }
}

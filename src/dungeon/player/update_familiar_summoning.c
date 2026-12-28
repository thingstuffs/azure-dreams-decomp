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


/* Advances the resource loading, object creation, and animation sequence. */
void update_familiar_summoning(ActorRecord *body, ObjectPosition *position, SpriteFrameState *animation, ActorRecord *actor) {

    u8 *animation_table;
    void *load_resource;
    void *spawn_resource;
    u32 object_flags;
    u16 animation_flags;
    DungeonItemEntry *resource_info;
    u32 state;
    u32 previous_state;
    ActorRecord *object;
    SpriteFrameState *object_scale;
    ObjectPosition *object_position;

    state = body->action_phase;
    resource_info = selected_item_record_alias.subject.item;
    switch (state) {
    case SUMMON_BEGIN:
        if (!(animation->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        animation->frameTable = familiar_save_restore_frames;
        set_sprite_animation_frame(animation, familiar_save_restore_frames[VIEW_DIRECTION(actor->creature.facing)], 0, 1);
        animation->flags |= SPRITE_UPLOAD_ALWAYS;
        create_familiar_deployment_effect_with_owner_state(body, position, animation);
        create_familiar_deployment_overlay(body, position, animation);
        previous_state = body->action_phase;
        body->action_phase = previous_state + 1;
        return;
    case SUMMON_REQUEST:
        load_resource = find_or_retain_sprite_resource_slot(resource_info->subtype, MONSTER_SLOT_SUMMONED);
        if (load_resource == 0) {
            previous_state = body->action_phase;
            body->action_phase = previous_state + 1;
            return;
        }
        loaded_entity_sprite_resource = queue_cd_resource(resource_info->subtype);
        load_monster_code_module(resource_info->subtype, load_resource, 0);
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
        spawn_resource = find_or_retain_sprite_resource_slot(resource_info->subtype, MONSTER_SLOT_SUMMONED);
        if (spawn_resource == 0) {
            return;
        }
        map_familiar_spawn_variant_code(selected_item_record_alias.subject.item);
        object = load_monster_code_module(resource_info->subtype, spawn_resource, 1)(MONSTER_SPAWN_HELPER | MONSTER_SPAWN_READY,
            actor->creature.target_tile_x, actor->creature.target_tile_y,
            actor->creature.ground_height - 0x20);
        if (object != 0) {
            actor->creature.target = object;
            familiar_record_slots[resource_info->flags & FAMILIAR_RECORD_MASK] = object;
            object_scale = NODE_HEADER(object)->sprite;
            object_scale->scale_x = object_scale->scale_y = ONE / 2;
            object_position = NODE_HEADER(object)->position;
            object_position->x.w.i = position->x.w.i;
            object_position->y.w.i = position->y.w.i;
            object_position->z.w.i = position->z.w.i - 0x10;
            func_80042640(object, object->creature.species);
            apply_actor_template_and_class(object, object->creature.species, resource_info);
            object_flags = object->creature.state_flags;
            object_flags |= ACTOR_ARRIVE_PENDING;
            object_flags |= ACTOR_PLAYER_AWARE;
            object->creature.state_flags = object_flags;
            replay_actor_status_slots(object);
            play_sound_if_enabled(AUDIO_FAMILIAR_MAGIC);
            end_actor_status_effects(object, STATUS_BLIND);
            end_actor_status_effects(object, STATUS_SLEEP);
            if (object->creature.mp == 0) {
                object->creature.mp = 1;
            }
        }
        animation_flags = 0x10;
        body->action_timer = animation_flags; body->action_phase++;
        return;
    case SUMMON_HOLD:
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }
        animation->frameTable = familiar_save_frames;
        set_sprite_animation_frame(animation, familiar_save_frames[VIEW_DIRECTION(actor->creature.facing)], 0, 1);
        previous_state = body->action_phase;
        body->action_phase = previous_state + 1;
        return;
    case SUMMON_END_POSE:
        animation_flags = animation->flags;
        if (!(animation_flags & SPRITE_ANIM_DONE)) {
            return;
        }
        animation_table = player_wait_frames;
        animation->flags = animation_flags & ~SPRITE_UPLOAD_ALWAYS;
set_animation:
        animation->frameTable = animation_table;
        set_sprite_animation_frame(animation, animation_table[VIEW_DIRECTION(actor->creature.facing)], 0, 1);
advance_state:
        previous_state = body->action_phase;
store_next_state:
        body->action_phase = previous_state + 1;
        return;
    case SUMMON_FINISH:
        if (actor->creature.target->creature.property_flags & ACTOR_MOTION_HELD) {
            return;
        }
        try_begin_familiar_removal(body, position, animation, resource_info);
        body->action_callback.player_handler = handle_player_input;
        advance_party_turn_fractions(actor->creature.next_actor_header);
        advance_non_party_turn_fractions(actor->creature.next_actor_header);
        g_dungeon_status.flags |= TURN_ACTORS_DUE | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
        return;
    }
}

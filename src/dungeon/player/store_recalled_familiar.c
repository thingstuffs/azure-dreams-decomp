#include "dungeon/player/familiar_record.h"
#include "engine/entity.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/player.h"
#include "dungeon/system.h"

#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/map_cell_flags.h"
#include "shared/audio_commands.h"

/* Copy the indexed record into storage, clear its owner slot, and trigger an effect. */
void store_recalled_familiar(PlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *unused_arg2, ActorRecord *owner) {
    s32 cleared_flags;
    u8 flags_index;
    DungeonItemEntry *slot_entry;
    void **source_table;
    u8 index_byte;
    s32 effect_mask;
    u8 effect_x;
    u8 effect_y;
    s32 record_index;
    s16 saved_index;
    void **record_table;
    void **record_slot;
    FamiliarRecord *stored_record;
    ActorRecord *source_record;
    FamiliarRecord *record_storage;
    ActorRecord *owner_record;
    SpriteFrameState *position;

    slot_entry = player->familiar_items[owner->creature.action_param];
    flags_index = slot_entry->flags;
    cleared_flags = flags_index & ~ITEM_IN_USE;
    flags_index &= FAMILIAR_RECORD_MASK;
    index_byte = flags_index;
    saved_index = index_byte;
    record_index = saved_index;
    source_table = familiar_record_slots;
    slot_entry->flags = cleared_flags;
    record_slot = source_table + record_index;
    source_record = *record_slot;
    if (get_entity_effect_value(&source_record->creature, STATUS_FROG) != 0) {
        source_record->creature.species = source_record->tail.scratch.common.unk_A8;
    }
    record_storage = &familiar_record_storage[record_index];
    *record_slot = record_storage;
    *record_storage = source_record->creature;
    record_table = familiar_record_slots;
    stored_record = record_table[saved_index];
    stored_record->property_flags &= ~ACTOR_PARTY_MEMBER;
    player->familiar_items[owner->creature.action_param] = 0;
    owner->creature.target->creature.state_flags |= ACTOR_LEAVE_PENDING;
    owner_record = owner->creature.target;
    position = NODE_HEADER(owner_record)->sprite;
    effect_x = position->tile_x;
    effect_y = position->tile_y;
    effect_mask = TILE_OTHER_SIDE_COUNT_MASK;
    if (owner_record->creature.state_flags & ACTOR_PLAYER_SIDE) {
        effect_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    /*
     * BUG: a lifted familiar shares Koh's tile. Recalling it clears that tile's occupancy too; skip this clear
     * while it is lifted.
     * Found and documented by the Azure Dreams community
     * (adrando.com/guide/bugs.html).
     */
    update_map_cell_flags_with_item_limit(effect_x, effect_y, effect_mask);
    play_sound_if_enabled(AUDIO_FAMILIAR_MAGIC);
}

#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "dungeon/item/actor_target.h"
#include "shared/game_state.h"
#include "engine/entity.h"
#include "dungeon/player/familiar_record.h"
#include "shared/actor_status_flags.h"
#include "slus.h"
#include "shared/direction.h"

/* Loads an item's familiar record into the actor, gives it a follow direction of its own and marks it aware of the
 * player. */
void apply_actor_template_and_direction(ActorRecord *actor, s16 unused, DungeonItemEntry *item)
{
    FamiliarRecord *template_entry;
    s32 slot;

    if (item != 0) {
        template_entry = &familiar_record_storage[item->flags & FAMILIAR_RECORD_MASK];
        copy_entity_record(actor, template_entry);
        actor->creature.property_flags &= ~ACTOR_ELEMENT_MASK;
        actor->creature.state_flags &= ~ACTOR_ELEMENT_MASK;
        actor->creature.property_flags |= template_entry->property_flags & ACTOR_ELEMENT_MASK;
        actor->creature.state_flags |= template_entry->state_flags & ACTOR_ELEMENT_MASK;
        slot = find_player_familiar_slot(actor);
        if (slot >= 0) {
            if (GAME_STATE->familiar_direction[slot] == GAME_STATE->familiar_direction[slot == 0 ? 1 : 0]) {
                GAME_STATE->familiar_direction[slot] = (GAME_STATE->familiar_direction[slot] + 1) & DIRECTION_MASK;
            }
            actor->creature.approach_direction = GAME_STATE->familiar_direction[slot];
            actor->creature.ai_mode = GAME_STATE->familiar_ai_mode[slot];
        }
    }
    actor->creature.state_flags |= ACTOR_PLAYER_AWARE;
}

/* Copy the item's familiar record to the actor, if there is an item, mark it aware of the player and, for species
 * from MONSTER_DRAGON to MONSTER_MAXIMUM, set the palette by class. */
void apply_actor_template_and_class(ActorRecord *entity, int species, DungeonItemEntry *item)
{
    apply_actor_template_and_direction(entity, species, item);
    set_monster_sprite_clut_by_class(entity);
}

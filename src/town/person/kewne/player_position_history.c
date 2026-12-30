/* Person record history. */
#include "town/person/kewne/player_position_history.h"
#include "town/player/record.h"
#include "town/person.h"

/* Fill all eight history entries with the position of view_reference_entity and the player's facing. */
void fill_position_history(void) {
    s32 record_index;
    ObjectPosition *player_position;
    TownPlayerRecord *player;

    record_index = 0;
    player_position = &view_reference_entity;
    player = &town_player_record;
    for (; record_index < 8; record_index++) {
        town_position_history[record_index].x = player_position->x.w.i;
        town_position_history[record_index].y = player_position->y.w.i;
        town_position_history[record_index].z = player_position->z.w.i;
        town_position_history[record_index].heading = player->facing;
    }
}

/* Shifts the eight-record history and stores the current values in the first record. */
void push_position_history(void)
{
    TownPositionHistoryEntry *newest_record;
    s32 record_index;

    record_index = 7;
    while (record_index > 0) {
        town_position_history[record_index].x = town_position_history[record_index - 1].x;
        town_position_history[record_index].y = town_position_history[record_index - 1].y;
        town_position_history[record_index].z = town_position_history[record_index - 1].z;
        town_position_history[record_index].heading = town_position_history[record_index - 1].heading;
        record_index--;
    }

    newest_record = town_position_history;
    newest_record->x = view_reference_entity.x.w.i;
    newest_record->y = view_reference_entity.y.w.i;
    newest_record->z = view_reference_entity.z.w.i;
    newest_record->heading = town_player_record.facing;
}

/* Copies three halfwords from the selected table entry into the destination. */
void load_position_history_entry(Fixed1616 *destination, s32 entry_index) {
    TownPositionHistoryEntry *table = town_position_history;
    TownPositionHistoryEntry *entry = table + entry_index;

    destination[0].w.i = entry->x;
    destination[1].w.i = entry->y;
    destination[2].w.i = entry->z;
}

/* Copy the saved heading from the selected history entry to the object. */
void copy_history_entry_heading(TownObjectRecord *object, s32 entry_index) {
    object->heading = town_position_history[entry_index].heading;
}

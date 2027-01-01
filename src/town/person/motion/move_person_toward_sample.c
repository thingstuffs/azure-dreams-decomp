#include "common.h"
#include "town/person/kewne/player_position_history.h"
#include "town/person/lookup_motion.h"
#include "town/person.h"
#include "town/person/motion.h"

/* Move the position halfway toward the adjusted target and update the object state. */
void move_person_toward_sample(TownObjectRecord *object, ObjectPosition *position) {
    Fixed1616 target_entries[6];
    s32 offset;
    s16 total_offset;
    u16 target_z;

    load_position_history_entry(target_entries, FOLLOWER_FOUR_PUSHES_BACK);
    offset = get_map_cell_height_offset(position);
    total_offset = offset;
    offset = advance_person_sine_offset(object);
    target_z = target_entries[2].w.i;
    total_offset += offset;
    target_entries[2].w.i = target_z - total_offset;
    position->x.w.i = (position->x.w.i + target_entries[0].w.i) / 2;
    position->y.w.i = (position->y.w.i + target_entries[1].w.i) / 2;
    position->z.w.i = (position->z.w.i + target_entries[2].w.i) / 2;
    copy_history_entry_heading(object, FOLLOWER_FOUR_PUSHES_BACK);
    if (object->work_90 >= 0x64) {
        object->state_callback = approach_person_sample;
        object->heading = 0;
        object->timer = 10;
    }
}

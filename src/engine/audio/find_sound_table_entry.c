#include "common.h"
#include "shared/game_state.h"
#include "engine/audio.h"
#include "engine/resource.h"

/* Returns the table entry for a sound ID, or null if it is absent. */
SpeakerSoundEntry *find_sound_table_entry(s32 sound_id)
{
    s32 index;

    index = find_resource_key_index(sound_id);
    if (index >= 0) {
        return (SpeakerSoundEntry *)GAME_STATE->unk_35C4[index];
    }
    return 0;
}

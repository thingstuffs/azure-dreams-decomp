#include "common.h"

#include "engine/resource.h"
#include "engine/resource/speaker_resource.h"
#include "slus/data.h"

/* Returns the entry list for the lookup key, or null if there is none. */
SpeakerResourceEntry *find_speaker_resource_entries(s32 lookup_key) {
    s32 index = find_resource_key_index(lookup_key);

    if (index < 0) {
        return NULL;
    }

    return resource_sentinel_values[index];
}

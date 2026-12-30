/* Runtime resource directory: key lookup, loading of missing entries and move to front. */
#include "slus/runtime_directory.h"
#include "common.h"
#include "dungeon/actor/spell_effect_cache_data.h"
#include "dungeon/system/menu_and_floor_cd_reads.h"
#include "engine/audio.h"
#include "engine/effect.h"
#include "engine/resource.h"
#include "engine/resource/konami_runtime_gp_count.h"
#include "engine/resource/speaker_resource.h"
#include "engine/scene.h"
#include "sdk/libgpu.h"
#include "shared/game_state.h"
#include "shared/runtime_dispatch.h"
#include "slus.h"
#include "slus/data.h"

static s32 runtime_directory_entry_count = 4;
static struct CdReadCommand *runtime_resource_load_target;

/* Return the index of a matching table key, or -1 if absent. */
s32 find_runtime_table_key_index(struct CdReadCommand *key) {
    s32 entry_index;
    s32 result;

    entry_index = 0;
    if (runtime_directory_entry_count > 0) {
        s32 entry_count;
        RuntimeResourceEntry *entry;

        entry_count = runtime_directory_entry_count;
        entry = runtime_resource_directory.entries;
        do {
            if (key == entry->key) {
                result = entry_index;
                return result;
            }
            entry_index++;
            entry++;
        } while (entry_index < entry_count);
    }

    result = -1;
    return result;
}

/* Moves the selected entry to the front, shifting preceding entries back one slot. */
void move_directory_entry_to_front(s32 index) {
    RuntimeResourceEntry selected;

    selected.key = runtime_resource_directory.entries[index].key;
    selected.images = runtime_resource_directory.entries[index].images;

    if (index > 0) {
        do {
            runtime_resource_directory.entries[index].key = runtime_resource_directory.entries[index - 1].key;
            runtime_resource_directory.entries[index].images = runtime_resource_directory.entries[index - 1].images;
            index--;
        } while (index > 0);
    }

    runtime_resource_directory.entries[0].key = selected.key;
    runtime_resource_directory.entries[0].images = selected.images;
}

/* Store the supplied read command in the directory slot, select its image buffer as the destination and load the
 * file. */
void load_indexed_resource_record(struct CdReadCommand *key, s32 entry_index) {
    RuntimeResourceEntry *entry;
    RuntimeResourceEntry *entries;
    void *paired_data;

    entries = runtime_resource_directory.entries;
    entry = &entries[entry_index];
    paired_data = entry->images;
    entry->key = key;
    runtime_resource_load_target = key;
    image_load_data_base = paired_data;
    file_load_com(key);

    if (runtime_dispatch_state.mode == SCENE_CATEGORY_DUNGEON) {
        spell_effect_selector_cache = SPELL_CACHE_RUNTIME_RESOURCE;
    }
}

/* Returns the key's index, assigning the last index if lookup fails or is bypassed. */
s32 find_or_load_runtime_resource_key(struct CdReadCommand *key) {
    s32 index;

    if (runtime_dispatch_state.mode == SCENE_CATEGORY_DUNGEON &&
        spell_effect_selector_cache != SPELL_CACHE_RUNTIME_RESOURCE) {
        index = -1;
    } else {
        index = find_runtime_table_key_index(key);
    }

    if (index == -1) {
        load_indexed_resource_record(key, runtime_directory_entry_count - 1);
        index = runtime_directory_entry_count - 1;
    }

    return index;
}

/* Processes the selected entry and uploads its two image regions to VRAM. */
s32 activate_resource_and_upload(s32 entry_group, s32 entry_index) {
    FadeManagerBody *fade_manager = &fade_manager_state;
    SpeakerResourceEntry *entries;
    struct CdReadCommand *read_command;
    s32 directory_index;

    if (entry_index >= 0) {
        entries = find_speaker_resource_entries(entry_group);
        if (entries != NULL) {
            read_command = entries[entry_index].read_command;
            if (read_command != NULL) {
                fade_manager->source = entries[entry_index].source;
                directory_index = find_or_load_runtime_resource_key(read_command);
                move_directory_entry_to_front(directory_index);

                LoadImage(resource_directory_upload_rectangles, runtime_resource_directory.entries[0].images);
                LoadImage(&resource_directory_upload_rectangles[1],
                          runtime_resource_directory.entries[0].images + 0x2000 / sizeof(u32));

                return directory_index;
            }
        }
    }

    return -1;
}

/* Returns whether the speaker has resource data at this index. */
s32 has_speaker_resource_data(s32 speaker_id, s32 entry_index) {
    SpeakerResourceEntry *entry_table;

    if (entry_index < 0 ||
        (entry_table = find_speaker_resource_entries(speaker_id), entry_table == NULL)) {
        return 0;
    }
    return entry_table[entry_index].read_command != NULL;
}

/* Return the speaker's saved resource selection state, or null if the speaker has no matching key. */
SpeakerSoundEntry *find_speaker_resource_state(s32 speaker_id) {
    s32 index;

    index = find_resource_key_index(speaker_id);
    if (index >= 0) {
        return &GAME_STATE->speaker_resource_states[index];
    }
    return NULL;
}

/* Sets up the resource directory: one entry in the dungeon, the four default entries elsewhere. */
void init_runtime_resource_directory(void) {
    GpTablePrefix default_state;

    __builtin_memcpy(&default_state, &runtime_directory_defaults, sizeof(default_state));
    if (runtime_dispatch_state.mode != SCENE_CATEGORY_DUNGEON) {
        runtime_resource_directory = runtime_directory_defaults;
        runtime_directory_entry_count = 4;
    } else {
        runtime_resource_directory.entries[0].key = NULL;
        runtime_resource_directory.entries[0].images = runtime_single_resource_data;
        runtime_directory_entry_count = 1;
    }
}

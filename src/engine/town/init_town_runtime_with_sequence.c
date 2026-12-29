#include "common.h"

#include "engine/graphics.h"
#include "engine/town.h"
#include "town/map/resource.h"
#include "shared/audio_commands.h"

/* Run the runtime sequence ending in town_seq_reserve(0x2B, 0x200). */
void init_town_runtime_with_sequence(void) {
    load_town_sprite_bundle_and_clear_alternates();
    load_initial_town_object_resources();
    town_seq_reserve(TOWN_STREAM_RUNTIME_INIT, AUDIO_PLAY_SEQUENCE);
}

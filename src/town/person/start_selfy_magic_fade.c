#include "town/person/effects.h"
#include "common.h"
#include "shared/object_index_slots.h"
#include "shared/town_object.h"
#include "slus.h"
#include "town/person.h"

#include "town/person/object/initialize_object_entries_api.h"
#include "town/person_callbacks_api.h"
#include "shared/disc_layout.h"




/* Play Selfi's disc cue, load the magic animations and clear the motion ID. Run finish_selfi_magic_fade to count
 * down 25 ticks before scaling. */
void start_selfi_magic_fade(TownObjectRecord *entity, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    sound_set_cd_cue_parameters(CD_CUE_FULL_LEVEL, DISC_TOWN_SOUND, TOWN_SOUND_SELFI_FROM, TOWN_SOUND_SELFI_TO);
    SD_Call(AUDIO_PLAY_CD_CUE);
    set_direction_animations((entity), sprite, selfi_magic_fade_heading_entries);
    object_index_slots[entity->slot].motion_id = 0;
    entity->handler = finish_selfi_magic_fade;
    entity->timer = 0x19;
}

#include "common.h"
#include "dungeon/monster/beldo_large.h"
#include "engine/scene/command_words.h"

enum { ENCOUNTER_IMAGE_SECTORS = 9, ENCOUNTER_IMAGE_FIRST_SECTOR = 0x30B2 };

/* Describes the read of one encounter image set: its sectors go to encounter_image_load_commands. */
CdReadCommand *prepare_encounter_resource_descriptor(s32 image_set) {
    CdReadCommand *descriptor = &beldo_encounter_cd_descriptor;

    /* The sector count stands above the low 23 bits of the address. */
    descriptor->sectors_and_destination =
        (u32)encounter_image_load_commands + PSX_KSEG0_BASE + (ENCOUNTER_IMAGE_SECTORS << CD_READ_SECTOR_SHIFT);
    descriptor->location = image_set * ENCOUNTER_IMAGE_SECTORS + ENCOUNTER_IMAGE_FIRST_SECTOR;
    return descriptor;
}

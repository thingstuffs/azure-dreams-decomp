#include "shared/town_person_ids.h"
#include "script_symbols.h"
#include "common.h"

#include "engine/object.h"
#include "engine/message/data.h"
#include "slus/data.h"

/* The text of a speaker's name; marks the entry as seen. Three entries take their text from elsewhere. */
u8 *get_speaker_name(s32 person_id) {
    set_resident_bits_for_matching_key(person_id);

    if (person_id == TOWN_PERSON_PLAYER) {
        return message_control_string_table[0];
    }

    if (person_id == TOWN_PERSON_KEWNE) {
        return resident_bitmap_special_value[0];
    }

    if (person_id == TOWN_PERSON_MIA && test_resident_bitmap_bit(Ft_mia_new) == 0) {
        return bitmap_fallback[0];
    }

    return speaker_name_table[person_id];
}

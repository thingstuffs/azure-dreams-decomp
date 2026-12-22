#ifndef SHARED_DEF_TABLE_H
#define SHARED_DEF_TABLE_H

/* Read-only 0x14-byte spell/action definition at D_8006DE24 (52 text rows).
 * create_actor_spell_effect selects normal_name at +0 or alternate_name at +8.
 * Each name is followed by its description; null text slots are allowed.
 * Keep the shared DefEntry name: non-spell consumers also inspect the trailing
 * action bytes, whose complete domains have not been established. */
typedef struct DefEntry {
    /* 0x00 */ const char *normal_name;
    /* 0x04 */ const char *normal_description;
    /* 0x08 */ const char *alternate_name;
    /* 0x0C */ const char *alternate_description;
    /* 0x10 */ unsigned char element_flags;
    /* 0x11 */ unsigned char status_effect_id;
    /* 0x12 */ unsigned char kind;
    /* 0x13 */ unsigned char range;
} DefEntry;

extern DefEntry item_action_definitions[];

/* DefEntry.kind. */
enum SpellAim {
    SPELL_AIM_TARGET = 2, /* the spell needs one chosen target (1 = along the heading, SPELL_AIM_LINE; 3 = open) */
};

#endif

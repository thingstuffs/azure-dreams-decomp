#ifndef SHARED_DEF_TABLE_H
#define SHARED_DEF_TABLE_H

/* One spell: row SpellId of the table (row 0 is empty, 51 spells). A monster casts it under normal_name; put on the weapon of
 * the player it is alternate_name (create_actor_spell_effect). Each name is followed by its description; the last three
 * spells have no weapon form. */
typedef struct SpellDefinition {
    /* 0x00 */ const char *normal_name;
    /* 0x04 */ const char *normal_description;
    /* 0x08 */ const char *alternate_name;
    /* 0x0C */ const char *alternate_description;
    /* 0x10 */ unsigned char element_flags;
    /* 0x11 */ unsigned char status_effect_id;
    /* 0x12 */ unsigned char kind;
    /* 0x13 */ unsigned char range;
} SpellDefinition;

extern SpellDefinition spell_definitions[];

/* SpellDefinition.kind: how the spell finds its target. */
enum SpellAim {
    SPELL_AIM_LINE = 1, /* flies along the heading of the caster */
    SPELL_AIM_TARGET = 2, /* needs one chosen target */
    SPELL_AIM_AROUND = 3, /* spreads from the caster: the waves and the rain */
};

#endif

#ifndef SHARED_SPELL_IDS_H
#define SHARED_SPELL_IDS_H

/* Numbers of the spells: the rows of spell_definitions, ActorAbility.id, SpellEffectHeader.spell_id. Every spell comes in
 * three forms, fire, water and wind, one after the other: (id - 1) / 3 is the spell and (id - 1) % 3 its element. */
enum SpellId {
    SPELL_NONE = 0, /* An empty slot or unenchanted attack has no spell to apply */
    SPELL_BREATH = 1,
    SPELL_NEABREATH = 2,
    SPELL_NOABREATH = 3,
    SPELL_SLED = 4,
    SPELL_NEASLED = 5,
    SPELL_NOASLED = 6,
    SPELL_BRID = 7,
    SPELL_NEABRID = 8,
    SPELL_NOABRID = 9,
    SPELL_RISE = 10,
    SPELL_NEARISE = 11,
    SPELL_NOARISE = 12,
    SPELL_POISON = 13,
    SPELL_NEAPOISON = 14,
    SPELL_NOAPOISON = 15,
    SPELL_DEAWALL = 16,
    SPELL_DEWALL = 17,
    SPELL_DEOWALL = 18,
    SPELL_DEAMIRROR = 19,
    SPELL_DEMIRROR = 20,
    SPELL_DEOMIRROR = 21,
    SPELL_DEAROCK = 22,
    SPELL_DEROCK = 23,
    SPELL_DEOROCK = 24,
    SPELL_DEAHEAL = 25,
    SPELL_DEHEAL = 26,
    SPELL_DEOHEAL = 27,
    SPELL_DEAFORTH = 28,
    SPELL_DEFORTH = 29,
    SPELL_DEOFORTH = 30,
    SPELL_LABLIND = 31,
    SPELL_LEBLIND = 32,
    SPELL_LOBLIND = 33,
    SPELL_LABIND = 34,
    SPELL_LEBIND = 35,
    SPELL_LOBIND = 36,
    SPELL_LASLEEP = 37,
    SPELL_LESLEEP = 38,
    SPELL_LOSLEEP = 39,
    SPELL_LADOWN = 40,
    SPELL_LEDOWN = 41,
    SPELL_LODOWN = 42,
    SPELL_LAGRAVE = 43,
    SPELL_LEOGRAVE = 44,
    SPELL_LOGRAVE = 45,
    SPELL_DARK_WAVE = 46, /* the game shows one name for all three; the numbers are added here */
    SPELL_DARK_WAVE_2 = 47,
    SPELL_DARK_WAVE_3 = 48,
    SPELL_ACID_RAIN = 49,
    SPELL_ACID_RAIN_2 = 50,
    SPELL_ACID_RAIN_3 = 51,
};

/* One-based element positions within each group of three spell IDs. */
enum SpellElementPosition {
    SPELL_FIRE_POSITION = 1, /* The first of a spell's three forms */
    SPELL_WATER_POSITION = 2, /* Select the water form in the middle of the group */
    SPELL_WIND_POSITION = 3, /* Select the wind form at the end of the group */
};

#endif

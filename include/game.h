#ifndef GAME_H
#define GAME_H

/* Reconstructed game types. Data table names, record sizes and field lists are cross-referenced from the
 * romAddresses/rowLength map of the Azure Dreams randomizer. These are facts about the binary only
 * (addresses, sizes and names are not copyrightable); no code was copied. Layouts marked "provisional" still
 * need exact field offsets to be confirmed. */

/* One ability (spell) slot: three bytes, no padding, so three slots fill +0x08..+0x10 of the
 * species template and of the actor that init_monster_from_stats seeds from it.  Action codes
 * 1..3 pick slot 0..2; create_actor_spell_effect reads the id and the effective level. */
typedef struct ActorAbility {
    unsigned char id; /* ability id; action handlers skip a slot whose id is zero */
    unsigned char effective_level; /* derived from stored_level by apply_entity_effects (doubled under TALENT_MAGIC_ATTACK_INCREASED, capped at 99); create_actor_spell_effect passes it on as the effect variant; use_magic_ball sets both to amount / 10 when the ball teaches a spell, and only slot 0's effective level to 0xFF when the ball casts it */
    unsigned char stored_level; /* base ability level: raise_entity_level increments it for a monster's spell of its own element or of none (cap 99, then moves it toward 99 by (99 - level) / levels_left); apply_entity_effects derives effective_level from it for every slot whose id is nonzero */
} ActorAbility;

/* ActorAbility.effective_level supplies the spell variant and marks casts from magic balls. */
enum SpellVariant {
    SPELL_VARIANT_MAGIC_BALL = 0xFF, /* Apply magic ball rules to the cast in place of a learned spell level */
};

/* ActorAbility arrays in the species template and the live and saved actor share these bounds. */
enum ActorAbilitySlots {
    ACTOR_LAST_ABILITY_SLOT = 2, /* The third and last spell slot */
    ACTOR_ABILITY_COUNT = 3, /* Reserve and scan one slot for each spell an actor can hold */
};

/* Twenty-four-byte species template, an entry of species_base_stats. init_monster_from_stats copies +0..+0x13 to the
 * actor and ORs the flag word at +0x14. The level-up readers use the first six bytes and the signed EXP-reward
 * halfword; ability updates use three ID/effective/stored-level triples at +8..+0x10. Initial zeroes at +7,
 * +0xB..+0x10 and +0x17 are live field bytes, not padding. */
typedef struct MonsterInitialStats {
    /* 0x00 */ unsigned char attack;
    /* 0x01 */ unsigned char defense;
    /* 0x02 */ unsigned char agility;
    /* 0x03 */ unsigned char luck;
    /* 0x04 */ unsigned char mp;
    /* 0x05 */ unsigned char hp;
    /* 0x06 */ short exp_reward;
    /* 0x08 */ ActorAbility abilities[ACTOR_ABILITY_COUNT];
    /* 0x11 */ unsigned char level;
    /* 0x12 */ unsigned char ai_mode; /* as FamiliarRecord.ai_mode: enum FamiliarBehavior */
    /* 0x13 */ unsigned char species; /* copied with the rest; init_monster_from_stats then stores the species of the call over the copy */
    /* 0x14 */ unsigned int flags;
} MonsterInitialStats;

#endif /* GAME_H */

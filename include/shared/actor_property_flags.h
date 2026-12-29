#ifndef SHARED_ACTOR_PROPERTY_FLAGS_H
#define SHARED_ACTOR_PROPERTY_FLAGS_H

/* Actor +0x14 properties. ACTOR_BASE_PLAYER_SIDE and ACTOR_PLAYER_SIDE of +0x1C are
 * set together for everything made for the player's side; a status changes only the
 * latter, which says whose side the actor is on now. Party membership
 * is also copied to +0x1C by familiar constructors. Resistance bits are set
 * by apply_entity_effects and suppress the matching active status. */
/* Genus bits are copied to live +0x1C too. apply_genus_change_item selects
 * the decoded fire/water/wind text when it writes 1/2/4 respectively. */
enum ActorPropertyFlags {
    ACTOR_ELEMENT_FIRE = 0x1,
    ACTOR_ELEMENT_WATER = 0x2,
    ACTOR_ELEMENT_WIND = 0x4,
    ACTOR_ELEMENT_MASK = 0x7,
    HIT_NOT_REFLECTED = 0x8, /* only in the elements of a hit: no barrier and no mirror shield sends it back (try_reflect_spell_with_mirror) */
    ACTOR_RESIST_BLIND = 0x10, /* blindness resistance; TALENT_BLIND_PROOF installs this resistance and clears active blindness */
    ACTOR_RESIST_PARALYSIS = 0x20, /* paralysis resistance; TALENT_PARALYSIS_PROOF installs this resistance and clears active paralysis */
    ACTOR_RESIST_POISON = 0x40, /* poison resistance; TALENT_POISON_PROOF installs this resistance and clears active poison */
    ACTOR_RESIST_MAGIC_BIND = 0x80, /* magic-bind resistance; TALENT_SPELL_PROOF installs it and clears active magic-bind */
    ACTOR_RESIST_SLEEP = 0x200, /* sleep resistance; TALENT_SLEEP_PROOF installs this resistance and clears active sleep */
    ACTOR_RESIST_CONFUSION = 0x400, /* confusion resistance; TALENT_CONFUSION_PROOF installs it and clears active confusion */
    ACTOR_BASE_PLAYER_SIDE = 0x2000, /* made for the player's side; get_entity_class gives a class to these alone and 0 to all others */
    ACTOR_PARTY_MEMBER = 0x4000, /* familiar/party membership used by constructors and status-message gating; independent of temporary current side */

    ACTOR_PUSHABLE = 0x100, /* species property: may be pushed */
    ACTOR_ONCE_PER_TURN_DONE = 0x8000, /* the one chance or step of this turn was used */
    ACTOR_ABILITY_ROLLED = 0x10000, /* ability chance rolled this turn */
    ACTOR_ATTACK_DODGED = 0x20000, /* target: the last attack against it missed */
    ACTOR_CAN_HOVER = 0x40000, /* species property, source of ACTOR_HOVERING */
    ACTOR_LIFTABLE = 0x80000, /* species property: may be lifted */
    ACTOR_MOTION_HELD = 0x100000, /* something else moves the actor, an effect or a carrier; its own update stops */
    ACTOR_LEAVE_AFTER_FADE = 0x400000, /* a stand-in must leave when its fade ends */
    ACTOR_EVENT_PENDING = 0x800000, /* a signal the creature takes once: to a Barong when an item is thrown its way and again when it arrives, to a boss for its next scene */
    ACTOR_ATTACK_ARRIVED = 0x1000000, /* target: the attack against it has struck or missed */
    ACTOR_ATTACK_MISSED = 0x4000000, /* attacker: the last attack missed */
    ACTOR_STAND_IN = 0x20000000, /* temporary body of another creature: removal reports no defeat and frees no slot */
};

#define ACTOR_CHARGED 0x40000000 /* a Golem holds its charge, until it punches, does anything else, falls asleep or has no MP; others do not count on it to move away */
#define ACTOR_CONFUSION_ROLLED 0x80000000 /* the random turn of a confused actor was made this turn; a macro keeps the unsigned type */

/* The first argument of a spawn routine (MonsterFactory). */
enum MonsterSpawnFlags {
    MONSTER_SPAWN_NON_SIDE_MASK = -4, /* Ignore the side bits when checking whether a wild monster can start asleep */
    /* Wild spawns can start asleep unless resistant. Arachne has a one-in-two chance and Naplass always sleeps. */
    MONSTER_SPAWN_WILD = 0,
    MONSTER_SPAWN_FAMILIAR = 1, /* gets ACTOR_PLAYER_SIDE and ACTOR_PARTY_MEMBER */
    MONSTER_SPAWN_HELPER = 2,   /* gets ACTOR_PLAYER_SIDE only: summoned, hatched or out of an egg bomb */
    MONSTER_SPAWN_STAND_IN = 3, /* as a helper, in the place of another creature (spawn_manoeva_transform_stand_in) */
    MONSTER_SPAWN_SIDE_MASK = 3,
    MONSTER_SPAWN_READY = 4     /* a wild one does not start asleep; the sprites of a helper are read already */
};

/* FamiliarRecord.talent_flags: the lasting abilities of the creature. build_actor_talent_name_list writes them out; where a
 * party member is asked about, the ability of either familiar protects the whole party. */
enum ActorTalentFlags {
    TALENT_QUICK = 0x1, /* turn speed doubled */
    TALENT_HP_INCREASED = 0x2, /* maximum HP is twice level_max_hp, capped at 255 */
    TALENT_MP_INCREASED = 0x4, /* maximum MP is twice level_max_mp, capped at 255 */
    TALENT_STRENGTH_INCREASED = 0x8, /* base_attack is twice attack, capped at 255 */
    TALENT_HARD = 0x10, /* base_defense is twice defense, capped at 255 */
    TALENT_GROWTH_PROMOTED = 0x20, /* the experience for an enemy it defeats is doubled, for the whole party */
    /* Doubles the experience pool before a party divides it. A victor outside the party gets the base reward.
     * Omitted from the talent list. */
    TALENT_REWARD_DOUBLED = 0x40,
    TALENT_MAGIC_ATTACK_INCREASED = 0x80, /* each spell acts at twice its level, at most 99; the stored level stays */
    TALENT_MP_USE_DECREASED = 0x100,
    TALENT_ATTACK_DOWN_RESIST = 0x4000, /* its attack is not lowered */
    TALENT_ELECTRIC_SHOCK = 0x8000, /* a quarter of the damage from a blow of a neighbour goes back to the attacker, never killing; the weapon or shield of the attacker can stop or lessen it */
    TALENT_RUSTPROOF = 0x10000, /* of a familiar: the weapon and shield of the party do not rust */
    TALENT_ABDUCT_PROOF = 0x20000, /* a Garuda does not carry it off; not listed */
    TALENT_BARK_PROOF = 0x40000, /* the bark of a Zu has no effect; not listed */
    TALENT_GUARDS_PLAYER_ITEMS = 0x80000, /* of a familiar: a Picket does not steal from the player; not listed */
    TALENT_BRAINWASH_PROOF = 0x100000,
    TALENT_ATROCIOUS = 0x200000, /* always angry */
    /* Favors the other creature's form in fusion. If both yield, the first supplies the form. Omitted from the
     * talent list. */
    TALENT_YIELDS_APPEARANCE = 0x400000,
    TALENT_KEEPS_APPEARANCE = 0x800000, /* fusion: this creature gives the result its form; it does not change its form from level 20 on either; an item gives this ability; not listed */
    TALENT_SLEEP_PROOF = 0x2000000,
    TALENT_CONFUSION_PROOF = 0x4000000, /* the status is still given and shown, but ACTOR_CONFUSED is cleared */
    TALENT_BLIND_PROOF = 0x8000000,
    TALENT_PARALYSIS_PROOF = 0x10000000,
    TALENT_POISON_PROOF = 0x20000000,
    TALENT_SPELL_PROOF = 0x40000000, /* clears ACTOR_MAGIC_BOUND; the routines that bind magic do not ask for it */
};

#endif

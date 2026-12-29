#ifndef SHARED_ENTITY_ACTION_SELECTORS_H
#define SHARED_ENTITY_ACTION_SELECTORS_H

/* species_feed_gains holds one halfword per monster species, indexed by FamiliarRecord.species. Each item group has
 * two bits for the gain from feeding. The item's handler in dungeon_category_action_handlers extracts those bits
 * and passes them to feed_actor_restore_mp. */
enum FeedGain {
    FEED_GAIN_NONE = 0,   /* no MP; the monster drops the item on the floor */
    FEED_GAIN_SMALL = 1,  /* 3 MP */
    FEED_GAIN_MEDIUM = 2, /* 50 MP; meat gives 10 */
    FEED_GAIN_LARGE = 3   /* 100 MP; a pita fruit and meat count as FEED_GAIN_MEDIUM */
};
enum {
    FEED_GAIN_MASK = 0x3,     /* after the shift; balls, scrolls, crystals, bells, glasses, loupes and sands have no shift */
    FEED_EGG_SHIFT = 2,       /* eggs */
    FEED_EQUIPMENT_SHIFT = 4, /* things with item flag 0x8000: swords, wands, shields */
    FEED_MEDICINE_SHIFT = 6,  /* herbs, seeds and the fruits that have an effect */
    FEED_FOOD_SHIFT = 8       /* the two fruits and the meat that are food */
};
typedef unsigned short EntityActionSelectors;
extern EntityActionSelectors species_feed_gains[];

#endif

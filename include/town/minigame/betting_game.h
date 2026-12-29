#ifndef TOWN_MINIGAME_BETTING_GAME_H
#define TOWN_MINIGAME_BETTING_GAME_H

/* The records of the wheel of fortune. The finished game (initialize_casino_minigame) and the old version of it
 * (old_wheel_initialize) keep the same ones. */

#include "common.h"
#include "shared/entity.h"
#include "town/scene/collision.h"

struct ObjectNodeHeader;

/* BettingGame.flags */
enum WheelFlag {
    WHEEL_CHOICE_MADE = 1, /* the player chose a field on this update; cleared at the end of each update */
    WHEEL_ROUND_OVER = 2, /* Marks the end of a payout, refund or loss. WHEEL_RESET clears it and no branch tests it. */
    WHEEL_BET_COUNTED = 8, /* the counter of the bet has run down */
};

/* State of the three fields that the player steps on */
enum WheelFieldState {
    WHEEL_FIELD_COME = 0, /* rises from the floor */
    WHEEL_FIELD_OPEN = 1, /* until one of the three is chosen */
    WHEEL_FIELD_GO = 2, /* another one was chosen: sinks */
    WHEEL_FIELD_CHOSEN = 3,
};

/* State of the signs that hang over the fields */
enum WheelSignState {
    WHEEL_SIGN_COME = 0, /* comes down */
    WHEEL_SIGN_SWING = 1, /* the speed grows downwards, */
    WHEEL_SIGN_SWING_BACK = 2, /* then upwards */
    WHEEL_SIGN_GO = 3, /* flies up when the bet is open */
    WHEEL_SIGN_SINE = 0xF0, /* floats on a sine wave; nothing sets it */
};

#define WHEEL_FIELD_SIXFOLD 0 /* The single sector of this field pays six times the bet */
#define WHEEL_FIELD_THREEFOLD 1 /* Pay three times the bet for the field covering the two odd sectors */
#define WHEEL_FIELD_TWOFOLD 2 /* Pay twice the bet for the three even sectors and slow the wheel more gradually */
#define WHEEL_NO_FIELD 3 /* BettingGame.selection while none of the fields 0 to 2 is chosen */

/* The wheel of fortune: BettingGame.state. */
enum WheelState {
    WHEEL_RESET = 0,
    WHEEL_CHOOSE = 1,        /* until the player steps to one of the three fields */
    WHEEL_BET = 2,
    WHEEL_TWIRL = 3,         /* the player turns on the spot, */
    WHEEL_READY = 4,         /* stands before the wheel, which turns now, and waits for the button, */
    WHEEL_RUN_UP = 5,        /* jumps towards the wheel, */
    WHEEL_HOP = 6,           /* hops on it */
    WHEEL_RIDE = 7,          /* and is carried round until it stands */
    WHEEL_COUNT = 8,         /* won: the counter of the bet runs down, then the coins fly out */
    WHEEL_PAY_OUT = 9,
    WHEEL_GIVE_BACK = 10,    /* the player leaves with the bet, or has lost it */
    WHEEL_TWIRL_ACROSS = 11, /* between WHEEL_TWIRL and WHEEL_READY: flies turning to the place before the wheel */
    WHEEL_TWIRL_LAND = 12
};

/* The turning of the wheel itself: BettingWheel.phase. */
enum WheelSpinPhase {
    WHEEL_SPIN_STANDS = 0,
    WHEEL_SPIN_SPEEDS_UP = 1,
    WHEEL_SPIN_EVEN = 2,
    WHEEL_SPIN_PICK_SECTOR = 3, /* while the player hops on the wheel, or after a turning bet is cancelled:
                                 * the wheel slows, and each update takes the result anew from its angle */
    WHEEL_SPIN_SLOWS_DOWN = 4,
    WHEEL_SPIN_RUNS_OUT = 5,
    WHEEL_SPIN_WON_BEGIN = 6,
    WHEEL_SPIN_WON_LIGHTS = 7
};

/* The controller of the game: it keeps the node of the wheel and those of the three fields to bet on.
 * Each of these nodes has a body that leads back to the controller. */
typedef struct BettingGame {
    /* 0x00 */ struct ObjectNodeHeader *center; /* the wheel (BettingWheel) */
    /* 0x04 */ struct ObjectNodeHeader *panels[3]; /* the fields (BettingPanel) */
    /* 0x10 */ s32 odds; /* a win pays the bet times this */
    /* 0x14 */ s32 bet;
    /* 0x18 */ s16 state; /* enum WheelState */
    /* 0x1A */ s16 timer; /* countdown of the states; the wheel adds up its angle in it */
    /* 0x1C */ s16 frame;
    /* 0x1E */ s16 bet_units; /* the bet in its smallest coins (one stands for 100 of the finished game's money, 1000 of the old one's);
                              * runs down when the bet is paid or given back */
    /* 0x20 */ u16 flags; /* enum WheelFlag */
    /* 0x22 */ s16 selection; /* the chosen field, or WHEEL_NO_FIELD */
    /* 0x24 */ s16 result; /* the field (0 to 2) whose sector was under the player when they landed on the wheel; of the six
                           * sectors one is 0, two are 1 and three are 2 */
} BettingGame;

/* BettingGame.odds is the number of sectors per half-turn divided by the winning sectors. */
enum WheelSectorCount {
    /* Divide the six sectors by the winning sector count to obtain the payout multiplier */
    WHEEL_SECTORS_PER_HALF = 6,
};

/* The turning wheel. Its collider stands at a place of its own (target): at or beside the player while they
 * are near the wheel, and at the centre of the wheel otherwise. */
typedef struct BettingWheel {
    /* 0x00 */ BettingGame *game;
    /* 0x04 */ s32 previous_x;
    /* 0x08 */ s32 previous_y;
    /* 0x0C */ SceneCollider scene;
    /* 0x24 */ u8 pad_24[0x30];
    /* 0x54 */ const u8 *interaction_script;
    /* 0x58 */ ObjectPosition target; /* the position of the collider */
    /* 0x70 */ s16 phase; /* enum WheelSpinPhase */
    /* 0x72 */ s16 phase_value; /* the speed of the wheel, and the counter of the lights after a win */
    /* 0x74 */ u16 stop_ticks;
} BettingWheel;

/* One of the three fields that the player steps on. */
typedef struct BettingPanel {
    /* 0x00 */ s16 state; /* enum WheelFieldState */
    /* 0x02 */ u8 pad_02[2];
    /* 0x04 */ BettingGame *game;
    /* 0x08 */ SceneCollider scene;
    /* 0x20 */ u8 pad_20[0x30];
    /* 0x50 */ const u8 *interaction_script;
    /* 0x54 */ s16 index; /* selects the mesh and the column on the screen */
} BettingPanel;

/* BettingCoin.state */
enum WheelCoinState {
    WHEEL_COIN_SHOW_COUNT = 0, /* shown while the bet is large enough */
    WHEEL_COIN_SET_FRAMES = 1,
    WHEEL_COIN_FALL = 2,
    WHEEL_COIN_BOUNCE = 3, /* the player takes it from here on */
    WHEEL_COIN_REST = 4,
    WHEEL_COIN_BLINK = 5,
    WHEEL_COIN_RETIRE = 6
};

/* A coin of the bet or of the payout. The controller fills one, and the routine that creates the node copies it whole
 * into the body. */
typedef struct BettingCoin {
    /* 0x00 */ s16 state; /* enum WheelCoinState */
    /* 0x02 */ s16 timer; /* updates left in the present state */
    /* 0x04 */ BettingGame *game; /* its WHEEL_BET_COUNTED takes every coin away */
    /* 0x08 */ SceneCollider scene;
    /* 0x20 */ u8 pad_20[0x30];
    /* 0x50 */ const u8 *interaction_script;
    /* 0x54 */ s16 kind; /* 0, 1, 2: worth 1, 10 or 100 of bet_units */
    /* 0x56 */ s16 stack_index; /* place in its stack: shown while it is below the digit of the bet */
} BettingCoin;

/* BettingCoin.kind indexes the wheel payout counts, reward values and coin sprites. */
enum WheelCoinKind {
    WHEEL_COIN_ONES = 0, /* Count and pay the ones digit of the wheel amount */
    WHEEL_COIN_TENS = 1, /* Count and pay the tens digit of the wheel amount */
    WHEEL_COIN_HUNDREDS = 2, /* Count and pay the hundreds digit of the wheel amount */
    WHEEL_COIN_KIND_COUNT = 3, /* Kinds of coins, each with a stack and a value */
};

/* What the controller fills to create coins: the 30 that stand in stacks beside the bet, and those that it throws for a payout. */
typedef struct BettingPayout {
    /* 0x00 */ BettingCoin coin; /* the next coin to create */
    /* 0x58 */ ObjectPosition position;
    /* 0x70 */ s16 remaining[WHEEL_COIN_KIND_COUNT]; /* only for a payout: coins of each kind still to throw */
} BettingPayout;

/* A sign that hangs over the fields: comes down, swings, and flies up when the bet is open. */
typedef struct BettingSign {
    /* 0x00 */ s16 state; /* enum WheelSignState */
    /* 0x02 */ u16 phase; /* of WHEEL_SIGN_SINE, 0 to 0x7F */
    /* 0x04 */ BettingGame *game;
} BettingSign;

/* The phase of the hovering sign, BettingSign.phase. */
enum WheelSignPhase {
    /* Wrap the sine counter to seven bits before using it to position the sign vertically */
    WHEEL_SIGN_PHASE_MASK = 0x7F,
};
void old_wheel_update_hovering_sprite(struct BettingSign *, ObjectPosition *);
void old_wheel_create_bouncing_pickup(struct BettingCoin *source_data, struct ObjectPosition *source_motion);
void old_wheel_update_choice_panel(struct BettingPanel *control_data, struct ObjectPosition *position, struct LitMeshSprite *output_data);

/* The older wheel converts between BettingGame.bet and bet_units. */
enum OldWheelBetUnit {
    OLD_WHEEL_BET_UNIT = 1000, /* Move one unit between the balance and the bet or convert winnings to coins */
};

#endif

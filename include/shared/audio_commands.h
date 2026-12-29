#ifndef SHARED_AUDIO_COMMANDS_H
#define SHARED_AUDIO_COMMANDS_H

/* Packed low-16-bit SD_Call queue commands; drain_audio_commands_and_service_channels dispatches by bits 8..11.
 * The 0x300 group controls CD cues and bits 12..15 select its control mode; these are not sample-bank indices. */
enum AudioCommand {
    AUDIO_CURSOR_MOVE = 0x502, /* menu cursor moves one step */
    AUDIO_MENU_CONFIRM = 0x503, /* menu choice confirmed */
    /* Plays when the settled HUD switches display bit 1 or the familiar marker changes target. */
    AUDIO_CURSOR_SLIDE = 0x507,
    AUDIO_LANDING = 0x508, /* Play on landing, when changing equipment and when putting an item in the bag */
    AUDIO_EAT = 0x509, /* Play with the eating message and when Barong produces a replacement item */
    AUDIO_ACCEPT = 0x514, /* choice accepted */
    AUDIO_CANCEL = 0x515, /* menu cancelled or closed */
    AUDIO_SLOT_REEL_STOP = 0x522, /* Plays just before an accepted Cross press stops the next reel. */
    AUDIO_SLOT_SPIN = 0x524, /* slot machine: reels spinning, requested every frame */
    AUDIO_GYM_RETURN = 0x525, /* The cue marks the end of the gym object's return flight, just before removal */
    AUDIO_SLOT_START = 0x526, /* slot machine: spin started */
    AUDIO_RADIAL_SWARM = 0x600, /* The cue starts a swarm of orbiting or spiralling particles around the player */
    /* 0x500 to 0x5FF are the same in the town and in the dungeon. */
    AUDIO_PANEL_TURN = 0x504, /* a menu panel that turns over passes the edge; also the turning choice list */
    /* The cue marks a non-coin pickup or a snowball run that hit all eight targets */
    AUDIO_PICKUP_OR_PERFECT_ROUND = 0x505,
    AUDIO_REFUSED = 0x506, /* a choice is not possible, an item does nothing or a load is too heavy; also a miss in two games */
    AUDIO_JUMP = 0x50A, /* the player leaves the ground */
    AUDIO_PUSH = 0x50B, /* Play as the player starts pushing, and on certain town interactions and particle impacts */
    AUDIO_PUT_DOWN = 0x50C, /* an item or a carried object is set down or thrown out */
    AUDIO_TRAP_DROP = 0x50D, /* A slam object or prison wall starts falling from above the target */
    AUDIO_SLEEP_BREATH_1 = 0x50E, /* the sleeping player, one after the other every 32 ticks */
    AUDIO_SLEEP_BREATH_2 = 0x50F,
    /* The cue marks a town attack, a response to a shot or a lifted creature breaking free */
    AUDIO_ATTACK_OR_REACTION = 0x510,
    AUDIO_THROW = 0x512, /* something is thrown */
    AUDIO_BURST_OR_DEFLECT = 0x513, /* The cue accompanies a burst of particles or a shot sent back at the thrower */
    AUDIO_COINS = 0x516, /* money is taken; also the sample for the volume of the effects */
    AUDIO_SPLASH = 0x517, /* something drops onto a tile that only floating monsters cross */
    AUDIO_LAUNCH = 0x518, /* The cue marks a shot taking flight, a jump variant or a teleport sprite flying up */
    AUDIO_TOWN_MOVEMENT = 0x519, /* The cue accompanies town movement and the pool cleaner's particle burst */
    AUDIO_TITLE_CONFIRM = 0x51A, /* Confirming either of the first two title choices plays this sound */
    AUDIO_NAPLASS_SLEEP = 0x51B, /* Play at the end of every other visible sleep animation cycle for Naplass */
    AUDIO_ITEM_DROP = 0x51C, /* Play as a dropped item appears and as Tyrant prepares each of its two wild hops */
    AUDIO_FEED_OR_GRAB = 0x51E, /* The cue marks feeding, including an MP drain, or a monster taking an item or egg */
    AUDIO_BARONG_STRETCH = 0x51F, /* The cue plays during the first two upward stretches as Barong replaces an item */
    AUDIO_FALL_ASLEEP = 0x520, /* an actor is put to sleep */
    AUDIO_PLACE_BET = 0x523, /* the counter of the bet comes up, slot machine and betting game */
    AUDIO_PICK_UP = 0x511, /* something is lifted or taken in hand */
    /* From 0x600 on the town has other sounds under the same numbers; these are the ones of the dungeon. */
    AUDIO_IMPACT_1 = 0x601, /* an attack or a spell hits; apply_attack_power_and_element_effects chooses between the two */
    AUDIO_IMPACT_2 = 0x602, /* also when the monsters of a den drop onto the floor */
    /* The cue marks a platform lift, Baloon's lift or particles starting to orbit a star pattern */
    AUDIO_LIFT_OR_STAR = 0x603,
    AUDIO_SWING_WEAPON = 0x605, /* the player attacks with a weapon, Saber cuts */
    AUDIO_SWING_FIST = 0x606, /* the player attacks without a weapon, Snowman breaks an obstacle */
    AUDIO_KRAKEN_CHARGE = 0x607, /* Play as Kraken starts its eight-tick forward charge */
    AUDIO_POISON = 0x608, /* Play with the particle burst when poison takes effect or deals damage */
    AUDIO_FAMILIAR_DEFEAT = 0x609, /* The cue plays when a defeated familiar is marked for removal */
    AUDIO_MANDARA_SPIN = 0x60A, /* The cue plays when Mandara announces its dance and begins a spin with a target */
    AUDIO_TYRANT_WOBBLE = 0x60B, /* Play as a wild Tyrant's color cycle starts over */
    AUDIO_TROLL_SHOOT = 0x60C,
    /* Play as the malicious light item creates its tile effect and prepares a chaos trap */
    AUDIO_MALICIOUS_LIGHT = 0x60D,
    AUDIO_BELDO_RING = 0x60E, /* A sound repeats every 16 ticks while Beldo's ring is active */
    /* Electric Shock sends damage back to the attacker with a flashing ellipse and this sound */
    AUDIO_DAMAGE_RETURN = 0x60F,
    AUDIO_CONFUSED = 0x611, /* an actor is confused */
    AUDIO_STATUS_GIVEN = 0x612, /* an actor is paralysed or blinded, or drains more magic; also the falling trap */
    AUDIO_FROG = 0x613, /* an actor is turned into a frog */
    AUDIO_GO_UP_TRAP = 0x614, /* Play when the go-up trap holds its victim and starts the lift effect */
    AUDIO_HARM = 0x615, /* an actor loses attack, defence, speed or a level, or gets a bad status */
    AUDIO_STAT_GAIN = 0x616, /* The sound accompanies items that raise speed, attack, defence, luck or level */
    AUDIO_SPECIAL_SUCCESS = 0x700, /* The sound marks a trap discovery, critical hit or successful wand effect */
    AUDIO_VERTICAL_MOTION = 0x701, /* The sound accompanies raising an egg, starting a hop and falling trap parts */
    /* The sound accompanies cures, MP boosts, protection from MP loss and preserving a monster's form */
    AUDIO_ITEM_BENEFIT = 0x702,
    AUDIO_SPELL_CAST = 0x703, /* a monster lets its spell go */
    AUDIO_FAMILIAR_MAGIC = 0x704, /* a familiar hatches, is called out or goes back */
    AUDIO_TELEPORT = 0x705, /* an actor vanishes to another place or comes out there */
    /* A sound plays as U-Boat sprays particles during scripted flight and charge attacks */
    AUDIO_U_BOAT_WAKE = 0x706,
    AUDIO_ATTACK_LAUNCH = 0x707, /* The cue marks Death launching into a leap or Weadog launching a projectile */
    /* Play as Cyclone sends its appetite spell toward a target to cure or inflict anorexia */
    AUDIO_CYCLONE_APPETITE = 0x708,
    /* Beldo's pulsing attachments play this sound on frames 4 and 12 while Beldo is on screen */
    AUDIO_BELDO_PART = 0x709,
    AUDIO_CURSE = 0x70A, /* a cursed item shows itself; also the trap that binds magic */
    AUDIO_MONSTER_STRIKE_1 = 0x808, /* the blow of a monster's attack, three kinds */
    AUDIO_MONSTER_STRIKE_2 = 0x804,
    AUDIO_MONSTER_STRIKE_3 = 0x809,
    /* The cue accompanies Baloon's vanishing burst and the start of Glacier's ice breath */
    AUDIO_ICE_OR_TELEPORT = 0x80A,
    AUDIO_ICE_BREAK = 0x80B, /* The sound plays when an ice block or wall of ice breaks */
    AUDIO_VOLCANO_SUMMON = 0x80C, /* Mark Volcano's summoning call whether or not a rock appears */
    /* The sound accompanies special abilities such as brainwashing, transformation and flute playing */
    AUDIO_MONSTER_ABILITY = 0x80D,
    AUDIO_MONSTER_LUNGE = 0x80E, /* a monster darts at its target */
    /* Mark a map reveal, floor flattening, gold conversion or the use of an item that charges the balls */
    AUDIO_ITEM_AND_MAP_EFFECT = 0x80F,
    AUDIO_DIVE = 0x800, /* U-Boat goes under the floor and comes up; Ghosh too */
    AUDIO_SURFACE = 0x801,
    AUDIO_LIFT_OFF = 0x802, /* A teleport orbit begins, or Garuda lifts its captive */
    /* Mark Golem charging up or moving from the jump to the strike in its jumping attack */
    AUDIO_GOLEM_CHARGE = 0x803,
    AUDIO_DEFEAT = 0x805, /* a defeated monster fades away */
    AUDIO_DEFEAT_2 = 0x806, /* the same for Ifrit and Manoeva */
    AUDIO_BALOON_DEFEAT = 0x807, /* Play as a defeated Baloon turns toward the camera, shrinks and starts spinning */
    AUDIO_NOISE_ATTACK = 0x810,
    AUDIO_STEALTH_VANISH = 0x811,
    AUDIO_DREAMIN_HYPNOSIS = 0x812,
    AUDIO_ARACHNE_STRIKE = 0x813, /* The sound plays when Arachne's attack checks for damage */
    /* The cue plays early in Barong's strike and at the damage check in Ifrit's attack */
    AUDIO_BARONG_IFRIT_ATTACK = 0x814,
    AUDIO_ZU_BARK = 0x815, /* Play when Zu creates the bark effect before holding the pose */
    /* Play when holy light is placed on a tile or a vertical particle burst requests sound */
    AUDIO_HOLY_BEAM = 0x816,
    AUDIO_EXPLOSION = 0x817, /* A bomb trap goes off, or the sparks after Beldo has shrunk */
    AUDIO_VIEW_SHAKE = 0x818, /* the ground shakes */
    /* The cue plays eight ticks before Beldo changes from the second form to the third */
    AUDIO_BELDO_TRANSFORM = 0x819,
    AUDIO_U_BOAT_RELEASE = 0x81B, /* U-Boat plays this cue as it marks its spell released */
    AUDIO_GENUS_CHANGE = 0x81C, /* Play with the color flash as a seed changes the target to fire, water or wind */
    /* This cue repeats every eight frames during both stages of the sparks from Beldo's ribbon hit */
    AUDIO_BELDO_RIBBON_SPARKS = 0x81D,
    /* The sequence controller stops the current music and can start a pending selection */
    AUDIO_SEQUENCE_STOP_REQUEST = 0x1200,
    AUDIO_STOP_CD_CUE = 0x1300, /* The CD cue controller sends the stream stop command */
    AUDIO_SET_MONO = 0x1, /* The driver switches to mono and mixes both CD channels equally */
    AUDIO_SET_STEREO = 0x2, /* The driver sets stereo sound, separates the CD channels and allows normal panning */
    /* The driver resets the CD mix and fade and clears current, pending and paused stream positions */
    AUDIO_RESET_CD_STREAM = 0x3,
    /* The driver silences all voices, clears the reverb memory and turns reverb back on */
    AUDIO_RESET_VOICES_AND_REVERB = 0x4,
    AUDIO_LOAD_BANK_0 = 0x11, /* The driver assigns the new payload to bank zero and schedules its load */
    AUDIO_LOAD_BANK_1 = 0x12, /* The driver stores the payload in bank one and marks its channel for loading */
    AUDIO_LOAD_BANK_2 = 0x14, /* The driver stores the payload in bank two and marks its channel for loading */
    AUDIO_LOAD_BANK_3 = 0x18, /* The driver stores the payload in bank three and marks its channel for loading */
    /* The sequence stops and the driver builds the primary stream marker table */
    AUDIO_SELECT_PRIMARY_MARKERS = 0x21,
    /* The sequence stops and the driver builds the secondary stream marker table */
    AUDIO_SELECT_SECONDARY_MARKERS = 0x22,
    AUDIO_STOP_SEQUENCE = 0x71, /* 0x70 group, one bit for each kind of sound: 1 the music sequence */
    AUDIO_STOP_EFFECTS = 0x72, /* 2 the voices of sound effects */
    AUDIO_STOP_CD = 0x74, /* 4 the CD stream */
    AUDIO_STOP_ALL = 0x7F,
    AUDIO_PAUSE_SEQUENCE = 0xE1, /* 0xE0 group, the same bits */
    AUDIO_PAUSE_STREAM = 0xE4,
    AUDIO_RESUME_SEQUENCE = 0xF1, /* 0xF0 group, the same bits */
    AUDIO_RESUME_STREAM = 0xF4, /* Restarts CD playback from the sector saved on pause. */
    AUDIO_FADE_SEQUENCE_FAST = 0xB1, /* fades the music sequence out, 15 a step */
    AUDIO_FADE_SEQUENCE = 0xC1, /* 4 a step */
    AUDIO_FADE_SEQUENCE_SLOW = 0xD1, /* 2 a step */
    AUDIO_FADE_CD_SLOW = 0xD4, /* A playing, unpaused CD stream fades out by two units per step */
    AUDIO_FADE_ALL_FAST = 0xBF, /* the same for the sequence and the stream; the voices of effects do not fade */
    AUDIO_FADE_ALL = 0xCF,
    /* Starts sequence zero of the loaded bank. The low nibble selects the sequence and the next reduces volume. */
    AUDIO_PLAY_SEQUENCE = 0x200,
    AUDIO_LEVEL_UP = 0x201, /* the second sequence of the dungeon's bank */
    AUDIO_FLOOR_EVENT = 0x2D1, /* The floor event requests the second sequence with a volume reduction of 26 units */
    AUDIO_FADE_CD = 0xC4, /* end of a message */
    AUDIO_FADE_CD_FAST = 0xB4, /* fades the CD stream fast (0xB0 ramp, mask 0x4: the stream task, parameter 0xF); also sent when a message goes on */
    AUDIO_PLAY_CD_CUE = 0x300, /* reads the current sound-stream cue and installs its pending sector range before playback setup */
    AUDIO_HATCH_TURN = 0x500, /* Each turn of a hatching egg; in the town also when the walk to a linked actor ends */
    /* The cue accompanies a familiar call, a screen flash or a bouncing casino coin */
    AUDIO_ITEM_EFFECT_OR_BOUNCE = 0x501,
    AUDIO_RESUME_CD = 0x4300, /* 0x300 cue-control group with mode 0x4000; dispatches AUDIO_RESUME_STREAM */
};

short SD_Call(int command);

/* From 0x600 on the town has sounds of its own under the numbers of the dungeon. */
enum TownAudioCommand {
    /* The sound plays as a town object breaks into pieces and releases the queued item */
    AUDIO_TOWN_BREAK_OBJECT = 0x600,
    AUDIO_TOWN_WANDERER_INTERACTION = 0x601, /* A sound plays once each time the player interacts with the wanderer */
    /* Start the 90-tick Tako cue at setup or when the target using the first timing column starts sinking */
    AUDIO_TOWN_TAKO_TIMED = 0x603,
    /* Play the town reaction sound as the person stops approaching the player and starts easing back */
    AUDIO_TOWN_REACTION_RETURN = 0x605,
    /* Both bicycle control modes repeat the riding sound at intervals that depend on speed */
    AUDIO_TOWN_BICYCLE_RIDE = 0x60A,
    /* A sound plays once when the player interacts with the bird, regardless of its movement */
    AUDIO_TOWN_BIRD_INTERACTION = 0x60B,
    /* Play the town cue after silencing all audio and just before starting movie JO002 */
    AUDIO_TOWN_MOVIE_START = 0x60C,
    AUDIO_TOWN_STOP_TAKO_TIMED = 0x1603, /* The Tako timer stops the sound it started with command 0x603 */
};

/* The bits that select a bank in SD_Call. */
enum AudioBankBit {
    AUDIO_SEQUENCE_BANK_BIT = 1, /* Load the sound set payload into slot zero for sequence playback */
    /* The first effects bank; shifted by a slot counted from zero it selects the bank of that slot */
    AUDIO_FIRST_EFFECT_BANK_BIT = 2,
    AUDIO_SECOND_EFFECT_BANK_BIT = 4, /* Send the second effects bank to slot two for the 0x600 cues */
    AUDIO_THIRD_EFFECT_BANK_BIT = 8, /* Send the third effects bank to slot three for the 0x700 cues */
};

/* The high four bits of an event of dispatch_audio_event. */
enum AudioEventGroup {
    AUDIO_MIX_GROUP = 0x00, /* The driver handles mix commands here, including switching between mono and stereo */
    /* Assign the pending sample payload to the selected bank and queue its channel for loading */
    AUDIO_LOAD_BANK_GROUP = 0x10,
    /* The driver stops the sequence and selects the primary or secondary stream marker table */
    AUDIO_MARKERS_GROUP = 0x20,
    AUDIO_STOP_GROUP = 0x70, /* Stop the sequence, effect voices or CD stream selected by the low bits */
    AUDIO_FADE_FAST_GROUP = 0xB0, /* Fade a selected playing sequence or stream by 15 per step unless paused */
    AUDIO_FADE_GROUP = 0xC0, /* Fade a selected playing sequence or stream by four per step unless paused */
    AUDIO_FADE_SLOW_GROUP = 0xD0, /* Fade a selected playing sequence or stream by two per step unless paused */
    AUDIO_PAUSE_GROUP = 0xE0, /* Pause the selected sequence or CD stream and keep its place for resumption */
    AUDIO_RESUME_GROUP = 0xF0, /* Restart the selected paused sequence or CD stream where it left off */
};

/* Bits 8 through 11 of the queued SD_Call command select the handler. */
enum AudioCommandGroup {
    AUDIO_GROUP_EVENT = 0, /* Route the low byte to the sound event dispatcher */
    AUDIO_GROUP_CD_CUE = 0x300, /* Send the operation to the CD stream controller */
    AUDIO_GROUP_COMMON_EFFECT = 0x500, /* Play or stop a common effect from the first effects bank */
    AUDIO_GROUP_SCENE_EFFECT = 0x600, /* Play or stop an effect from the second effects bank */
    AUDIO_GROUP_SPECIAL_EFFECT = 0x700, /* Route effects such as dungeon spells to the third effects bank */
    /* Play or stop an effect stored above the music programs in the sequence bank */
    AUDIO_GROUP_SEQUENCE_EFFECT = 0x800,
};

/* These masks extract the handler group and operation from an SD_Call word. */
enum AudioCommandField {
    AUDIO_GROUP_MASK = 0xF00, /* Extract the command group before dispatch or effect bank selection */
    AUDIO_OPERATION_MASK = 0xF000, /* Extract the operation from the high nibble of a playback request */
};

/* The high nibble of a playback request selects the operation on a sequence or CD cue. */
enum AudioOperation {
    AUDIO_OP_PLAY = 0, /* Start playback without a requested fade-in */
    AUDIO_OP_STOP = 0x1000, /* Stop the selected sequence, CD stream or matching effect voices */
    AUDIO_OP_PAUSE = 0x2000, /* Pause sequence or CD playback and retain its position */
    AUDIO_OP_RESUME = 0x4000, /* Continue the paused sequence or CD stream */
    AUDIO_OP_FADE_IN_SLOW = 0x8000, /* Start the sequence and raise its level by two per fade step */
    AUDIO_OP_FADE_IN_FAST = 0x9000, /* Start the sequence and raise its level by four per fade step */
};

/* SD_Call selects these sounds while the catalog is active. */
enum CatalogAudioCommand {
    AUDIO_CATALOG_CLOSE = 0x700, /* Play when Circle is pressed in the catalog grid */
    AUDIO_CATALOG_OPEN = 0x701, /* Play when the catalog display starts */
    AUDIO_CATALOG_PAGE_TURN = 0x702, /* Play when entering, changing or leaving a detail page */
};

/* The snowball game sends these play and stop commands to SD_Call. */
enum SnowballAudioCommand {
    AUDIO_SNOWBALL_ROLL = 0x700, /* Start the rolling sound when the actor is released */
    AUDIO_SNOWBALL_GUTTER = 0x701, /* Play once as the rolling actor enters the gutter */
    AUDIO_SNOWBALL_HIT = 0x702, /* Play for each of the first six targets hit */
    AUDIO_SNOWBALL_HIGH_HIT = 0x703, /* Play on the seventh and eighth targets hit in a round */
    AUDIO_SNOWBALL_STOP_ROLL = 0x1700, /* Stop the rolling sound when the actor finishes the run */
    AUDIO_SNOWBALL_STOP_GUTTER = 0x1701, /* Stop the gutter sound when the roll ends */
};

/* The betting wheel sends these sounds to SD_Call. */
enum WheelAudioCommand {
    AUDIO_WHEEL_CHOOSE = 0x700, /* Play as wheel betting opens */
    AUDIO_WHEEL_TICK = 0x701, /* Play each time the wheel crosses an angular division */
};

#endif

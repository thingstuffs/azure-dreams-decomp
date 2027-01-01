#ifndef FRONTEND_CARD_CARD_STATUS_H
#define FRONTEND_CARD_CARD_STATUS_H

/* What each chooser reports after polling. A reset or repeated error also gives zero. */
enum CardPresence {
    CARD_PORT_ABSENT = 0,
    CARD_PORT_PRESENT = 1
};

/* What the four events of a memory card tell, the same for the software and the hardware events */
enum CardEvent {
    CARD_EVENT_NONE = 0,
    CARD_EVENT_DONE = 1,
    CARD_EVENT_ERROR = 2,
    CARD_EVENT_TIMEOUT = 3, /* no card in the slot */
    CARD_EVENT_NEW = 4 /* a card that was put in since the last access; after a load, one without a format */
};

/* Which of the two event sets the running request ends with */
enum CardEventSet {
    CARD_EVENTS_SOFTWARE = 0,
    CARD_EVENTS_HARDWARE = 1
};

/* The request that runs on the selected slot */
enum CardOperation {
    CARD_OPERATION_NONE = 0,
    CARD_OPERATION_INFO = 1, /* is a card there? */
    CARD_OPERATION_CLEAR = 2, /* takes the mark of a new card away */
    CARD_OPERATION_LOAD = 3 /* reads the directory; the menus ask for patience */
};

/* Result of these requests, and of formatting a card */
enum CardStatus {
    CARD_STATUS_PENDING = 0,
    CARD_STATUS_READY = 1, /* the card known from before, or just formatted */
    CARD_STATUS_CHANGED = 2, /* a card not known from before, its directory has been read */
    CARD_STATUS_UNFORMATTED = 3,
    CARD_STATUS_NO_CARD = 4,
    CARD_STATUS_FAILED = 5 /* damaged card or failed request */
};

#endif

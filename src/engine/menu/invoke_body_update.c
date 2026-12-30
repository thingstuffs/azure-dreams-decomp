#include "town/menu/motion.h"
/* Call the update routine that the body starts with. */
void invoke_body_update(MenuMotionBody *body, struct ObjectPosition *position, struct SpriteFrameState *sprite) {
    body->update(body, position, sprite);
}

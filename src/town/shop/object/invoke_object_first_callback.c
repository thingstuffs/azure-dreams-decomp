#include "common.h"
#include "town/shop/object.h"
/* Call the update callback in the object's first field, passing the object itself. */
void invoke_object_first_callback(ShopFirstCallbackObject *obj) {
    obj->first_callback(obj);
}

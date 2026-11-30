//
// container_of: from a pointer to a member back to the struct that holds it.
// Used by the AST (Node base) and by the IR (IrInstr base).
//

#ifndef BOMI_CONTAINER_OF_H
#define BOMI_CONTAINER_OF_H

#include <stddef.h>

#define container_of(member_ptr, container_type, member_name) \
    ((container_type*)((char*)(member_ptr) - offsetof(container_type, member_name)))

#endif //BOMI_CONTAINER_OF_H

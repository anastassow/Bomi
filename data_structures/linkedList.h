//
// Created by Dimitar Anastassov on 21.10.26.
//

#ifndef BOMI_LINKEDLIST_H
#define BOMI_LINKEDLIST_H

#include "frontend/ast.h"

#define list_for_each(item, list) \
      for (struct Node* item = (list) ? (list)->head : NULL; item; item = item->next)

typedef struct LinkedList {
    struct Node* head;
    struct Node* tail;
} LinkedList;

LinkedList* list_new(void);
void        list_push(LinkedList* list, struct Node* item);
void        list_push_front(LinkedList* list, struct Node* item);
void        list_append(LinkedList* destination, LinkedList* source);
size_t      list_length(const LinkedList* list);
void        list_free(LinkedList* list);

#endif //BOMI_LINKEDLIST_H

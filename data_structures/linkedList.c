//
// Created by Dimitar Anastassov on 21.10.26.
//

#include "data_structures/linkedList.h"
#include "frontend/ast.h"

#include <stdlib.h>

LinkedList* list_new(void) {
    LinkedList* list = (LinkedList*) calloc(1, sizeof(LinkedList));

    return list;
}

void list_push(LinkedList* list, Node* item) {
    if (!item) return;
    if (list->tail) list->tail->next = item;
    else            list->head = item;
    list->tail = item;
}

void list_push_front(LinkedList* list, struct Node* item) {
    if (!item) return;

    item->next = list->head;
    list->head = item;

    if (!list->tail) list->tail = item;
}

void list_append(LinkedList* destination, LinkedList* source) {
    if (!source) return;

    if (source->head) {
        if (destination->head)  destination->tail->next = source->head;
        else                    destination->head = source->head;

        destination->tail = source->tail;                               //
    }
    free(source);
}

size_t list_length(const LinkedList* list) {
    size_t count = 0;
    Node* curr = list->head;
    while (curr) {
        count++;
        curr = curr->next;
    }

    return count;
}

void list_free(LinkedList* list) {
    if (!list) return;

    Node* item = list->head;
    while (item) {
        Node* next = item->next;
        free_tree(item);
        item = next;
    }
    free(list);
}

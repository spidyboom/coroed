#pragma once

#include <stddef.h>

// @spidyboom

/**
 * Узел двусвязного списка.
 * Встраивается в структуры, которые нужно объединять в списки.
 */
struct list_node {
  struct list_node* next;
  struct list_node* prev;
};

/**
 * Инициализировать голову списка (пустой список).
 * В пустом списке head->next == head->prev == head.
 */
static inline void list_init(struct list_node* head) {
  head->next = head;
  head->prev = head;
}

/**
 * Проверить, пуст ли список.
 */
static inline int list_is_empty(const struct list_node* head) {
  return head->next == head;
}

/**
 * Добавить узел в хвост списка.
 */
static inline void list_push_back(struct list_node* head, struct list_node* node) {
  struct list_node* prev = head->prev;
  prev->next = node;
  node->prev = prev;
  node->next = head;
  head->prev = node;
}

/**
 * Извлечь узел из головы списка. Возвращает NULL, если список пуст.
 */
static inline struct list_node* list_pop_front(struct list_node* head) {
  if (list_is_empty(head)) {
    return NULL;
  }
  struct list_node* node = head->next;
  node->next->prev = head;
  head->next = node->next;
  node->next = node;
  node->prev = node;
  return node;
}

/**
 * Удалить узел из списка (где бы он ни находился).
 */
static inline void list_remove(struct list_node* node) {
  node->prev->next = node->next;
  node->next->prev = node->prev;
  node->next = node;
  node->prev = node;
}

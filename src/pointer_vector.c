#include "point_vector.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

#define DEFAULT_CAPACITY 4

PointerVector *pv_create(uint64_t initial_capacity) {
  PointerVector *vec = (PointerVector *)malloc(sizeof(PointerVector));
  if (!vec)
    return NULL;

  vec->size = 0;
  vec->capacity = (initial_capacity > 0) ? initial_capacity : DEFAULT_CAPACITY;
  vec->data = (void **)malloc(vec->capacity * sizeof(void *));

  if (!vec->data) {
    free(vec);
    return NULL;
  }

  return vec;
}

void pv_init(PointerVector *vec, uint64_t initial_capacity) {
  vec->data = malloc(initial_capacity * sizeof(void *));
  vec->size = 0;
  vec->capacity = initial_capacity;
}

void pv_free(PointerVector *vec) {
  if (!vec) {
    return;
  }
  vec->size = vec->capacity = 0;
  if (vec->data) {
    free(vec->data);
    vec->data = NULL;
  }
  free(vec);
}

void pv_push_back(PointerVector *vec, void *ptr) {
  if (vec->size >= vec->capacity) {
    // 扩容策略：容量翻倍
    uint64_t new_capacity = vec->capacity == 0 ? 1 : vec->capacity * 2;
    pv_resize(vec, new_capacity);
  }
  vec->data[vec->size++] = ptr;
}

void *pv_at(PointerVector *vec, uint64_t index) {
  assert(index < vec->size); // 边界检查
  return vec->data[index];
}

uint64_t pv_size(const PointerVector *vec) { return vec->size; }

void pv_clear(PointerVector *vec) {
  for (uint64_t i = 0; i < vec->capacity; i++) {
    vec->data[i] = NULL;
  }
  vec->size = 0; // 仅重置大小，不释放内存
}

void pv_resize(PointerVector *vec, uint64_t new_capacity) {
  if (new_capacity < vec->size) {
    vec->size = new_capacity; // 缩小容量时截断数据
  }
  vec->data = realloc(vec->data, new_capacity * sizeof(void *));
  vec->capacity = new_capacity;
}

bool pv_reserve(PointerVector *vec, uint64_t new_capacity) {
  if (!vec)
    return false;
  if (new_capacity <= vec->capacity)
    return true;

  void **new_data = (void **)realloc(vec->data, new_capacity * sizeof(void *));
  if (!new_data)
    return false; // 内存分配失败

  memset(new_data + vec->capacity, 0,
         (new_capacity - vec->capacity) * sizeof(void *));

  vec->data = new_data;
  vec->capacity = new_capacity;
  return true;
}

bool pv_empty(PointerVector *vec) { return vec->size == 0; }
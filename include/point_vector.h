
#ifndef POINTER_VECTOR_H
#define POINTER_VECTOR_H

#include <stddef.h> // for uint64_t
#include <stdbool.h>
#include <stdint.h>

typedef struct {
  void **data;     // 指针数组
  uint64_t size;     // 当前元素数量
  uint64_t capacity; // 当前容量
} PointerVector;

PointerVector* pv_create(uint64_t initial_capacity);

// 初始化
void pv_init(PointerVector *vec, uint64_t initial_capacity);

// 释放内存
void pv_free(PointerVector *vec);

// 添加元素到末尾
void pv_push_back(PointerVector *vec, void *ptr);

// 访问元素（带边界检查）
void *pv_at(PointerVector *vec, uint64_t index);

// 获取当前元素数量
uint64_t pv_size(const PointerVector *vec);

// 清空所有元素（不释放内存）
void pv_clear(PointerVector *vec);

// 调整容量
void pv_resize(PointerVector *vec, uint64_t new_capacity);

bool pv_reserve(PointerVector* vec, uint64_t new_capacity);

bool pv_empty(PointerVector* vec);

#endif
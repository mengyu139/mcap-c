#ifndef BYTE_VECTOR_H
#define BYTE_VECTOR_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
  uint8_t *data;   // 数据指针（等同于std::byte）
  uint64_t size;     // 当前元素数量
  uint64_t capacity; // 总容量
} ByteVector;

ByteVector *ByteVector_Create(uint64_t initial_capacity);

void ByteVector_Destroy(ByteVector *vec);

bool ByteVector_Reserve(ByteVector *vec, uint64_t new_capacity);

bool ByteVector_Insert(ByteVector *vec, const uint8_t *data, uint64_t size);

bool ByteVector_Resize(ByteVector *vec, uint64_t new_size, uint8_t fill_value);

int ByteVector_Size(ByteVector *vec);

uint8_t *ByteVector_Data(ByteVector *vec);

bool ByteVector_Empty(ByteVector *vec);

void ByteVector_Print(ByteVector *vec);

void ByteVector_Clear(ByteVector *vec);

#endif // BYTE_VECTOR_H

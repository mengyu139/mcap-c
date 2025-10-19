#include "byte_vector.h"
#include <stdlib.h>
#include <string.h>

ByteVector *ByteVector_Create(uint64_t initial_capacity) {
  ByteVector *vec = (ByteVector *)malloc(sizeof(ByteVector));
  if (!vec)
    return NULL;

  vec->size = 0;
  vec->capacity = initial_capacity > 0 ? initial_capacity : 1;
  vec->data = (uint8_t *)malloc(vec->capacity * sizeof(uint8_t));

  if (!vec->data) {
    free(vec);
    return NULL;
  }

  return vec;
}

void ByteVector_Destroy(ByteVector *vec) {
  if (vec) {
    if (vec->data) {
      free(vec->data);
    }
    free(vec);
  }
}

void ByteVector_Print(ByteVector *vec) {
  if (!vec) {
    return;
  }
  // for (uint64_t i = 0; i < vec->size; i++) {
  //   printf("%c", (char)vec->data[i]);
  // }
  // printf("\n");
}

bool ByteVector_Reserve(ByteVector *vec, uint64_t new_capacity) {
  if (!vec || new_capacity <= vec->capacity)
    return true;

  uint8_t *new_data =
      (uint8_t *)realloc(vec->data, new_capacity * sizeof(uint8_t));
  if (!new_data)
    return false;

  vec->data = new_data;
  vec->capacity = new_capacity;
  return true;
}

bool ByteVector_Insert(ByteVector *vec, const uint8_t *data, uint64_t size) {
  if (!vec || !data || size == 0)
    return false;

  // 检查是否需要扩容
  if (vec->size + size > vec->capacity) {
    uint64_t new_capacity = vec->capacity;
    while (new_capacity < vec->size + size) {
      new_capacity *= 2;
    }

    uint8_t *new_data =
        (uint8_t *)realloc(vec->data, new_capacity * sizeof(uint8_t));
    if (!new_data)
      return false;

    vec->data = new_data;
    vec->capacity = new_capacity;
  }

  memcpy(vec->data + vec->size, data, size);
  vec->size += size;
  return true;
}

bool ByteVector_Resize(ByteVector *vec, uint64_t new_size, uint8_t fill_value) {
  if (!vec)
    return false;

  if (new_size > vec->capacity) {
    if (!ByteVector_Reserve(vec, new_size))
      return false;
  }

  if (new_size > vec->size) {
    memset(vec->data + vec->size, fill_value, new_size - vec->size);
  }

  vec->size = new_size;
  return true;
}

int ByteVector_Size(ByteVector *vec) { return vec->size; }

uint8_t *ByteVector_Data(ByteVector *vec) { return vec->data; }

bool ByteVector_Empty(ByteVector *vec) { return vec->size == 0; }

void ByteVector_Clear(ByteVector *vec) {
  if (!vec)
    return;

  if (vec->data) {
    memset(vec->data, 0, vec->capacity); // 用0x55覆盖（可自定义）
  }
  vec->size = 0;
}
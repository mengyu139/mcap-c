#include "crc32.h"
#include <stdalign.h> // 添加对齐支持头文件
#include <stdint.h>
#include <stdlib.h>

uint32_t crc32Final(uint32_t crc) { return crc ^ 0xffffffff; }

// 辅助函数：读取小端序的 uint32_t
uint32_t getUint32LE(const uint8_t *data) {
  return ((uint32_t)data[0]) | ((uint32_t)data[1] << 8) |
         ((uint32_t)data[2] << 16) | ((uint32_t)data[3] << 24);
}

// CRC32 更新函数（C 实现）
uint32_t crc32Update(uint32_t *crc_table, uint32_t prev, uint8_t *data,
                     int length) {
  if (data == NULL || length <= 0) {
    return prev; // 防御性编程：处理无效输入
  }

  uint32_t r = prev;
  size_t offset = 0;

  // 修复1：使用 uintptr_t 和 alignof 进行正确对齐检查
  while (((uintptr_t)(data + offset) % alignof(uint32_t) != 0) &&
         offset < (size_t)length) {
    r = crc_table[(r ^ data[offset]) & 0xFF] ^ (r >> 8);
    offset++;
  }

  if (offset == (size_t)length) {
    return r;
  }

  // 修复2：确保剩余字节足够处理
  size_t remainingBytes = (size_t)length - offset;

  // 处理 8 字节块（2个 uint32_t）
  while (remainingBytes >= 8) {
    r ^= getUint32LE(data + offset);
    uint32_t r2 = getUint32LE(data + offset + 4);

    r = crc_table[0 * 256 + ((r2 >> 24) & 0xFF)] ^
        crc_table[1 * 256 + ((r2 >> 16) & 0xFF)] ^
        crc_table[2 * 256 + ((r2 >> 8) & 0xFF)] ^
        crc_table[3 * 256 + ((r2 >> 0) & 0xFF)] ^
        crc_table[4 * 256 + ((r >> 24) & 0xFF)] ^
        crc_table[5 * 256 + ((r >> 16) & 0xFF)] ^
        crc_table[6 * 256 + ((r >> 8) & 0xFF)] ^
        crc_table[7 * 256 + ((r >> 0) & 0xFF)];

    offset += 8;
    remainingBytes -= 8;
  }

  // 处理剩余字节
  while (offset < (size_t)length) {
    r = crc_table[(r ^ data[offset]) & 0xFF] ^ (r >> 8);
    offset++;
  }

  return r;
}

void CRC32Table_Destroy(uint32_t *table) {
  if (!table) {
    return;
  }
  free(table);
}

uint32_t *CRC32Table_Create() {
  uint64_t Polynomial = 0xedb88320;
  uint64_t table_size = 256 * 8;
  uint32_t *table = (uint32_t *)malloc(sizeof(uint32_t) * table_size);
  if (!table) {
    return NULL;
  }

  for (uint32_t i = 0; i < 256; i++) {
    uint32_t r = i;
    r = ((r & 1) * Polynomial) ^ (r >> 1);
    r = ((r & 1) * Polynomial) ^ (r >> 1);
    r = ((r & 1) * Polynomial) ^ (r >> 1);
    r = ((r & 1) * Polynomial) ^ (r >> 1);
    r = ((r & 1) * Polynomial) ^ (r >> 1);
    r = ((r & 1) * Polynomial) ^ (r >> 1);
    r = ((r & 1) * Polynomial) ^ (r >> 1);
    r = ((r & 1) * Polynomial) ^ (r >> 1);
    table[i] = r;
  }
  for (size_t i = 256; i < table_size; i++) {
    uint32_t value = table[i - 256];
    table[i] = table[value & 0xff] ^ (value >> 8);
  }
  return table;
}
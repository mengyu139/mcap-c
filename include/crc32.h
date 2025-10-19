
#ifndef MCAP_CRC32_H
#define MCAP_CRC32_H

#include <stddef.h>
#include <stdint.h>

// 假设 CRC32_TABLE 已定义（需提前初始化）
// extern const uint32_t CRC32_TABLE[256 * 8];

uint32_t crc32Final(uint32_t crc);

// 辅助函数：读取小端序的 uint32_t
uint32_t getUint32LE(const uint8_t *data);

// CRC32 更新函数（C 实现）
uint32_t crc32Update(uint32_t *crc_table, uint32_t prev, uint8_t *data, int length);

uint32_t *CRC32Table_Create();
void CRC32Table_Destroy(uint32_t *table);
#endif
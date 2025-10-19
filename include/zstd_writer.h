#ifndef ZTSD_WRITER_H
#define ZTSD_WRITER_H

#include <stdint.h>
#include "byte_vector.h"
#include "crc32.h"
#include "types.h"
#include "zstd.h"

typedef struct {
  ZSTD_CCtx *zstdContext_;
  ByteVector *uncompressedBuffer_;
  ByteVector *compressedBuffer_;
  bool crcEnabled;
  uint32_t crc_;
  uint32_t* crc32_table;

} ZStdWriter;

ZStdWriter *ZStdWriter_Create(uint64_t chunkSize, bool crc);

void ZStdWriter_Destroy(ZStdWriter *writer);

void ZStdWriter_handleWrite(ZStdWriter *writer, uint8_t *data, uint64_t size);

int ZStdWriter_end(ZStdWriter *writer);

void ZStdWriter_ResetCRC(ZStdWriter *writer);

bool ZStdWriter_Empty(ZStdWriter *writer);
void ZStdWriter_Clear(ZStdWriter *writer);

uint8_t *ZStdWriter_Data(ZStdWriter *writer);

uint64_t ZStdWriter_compressedSize(ZStdWriter *writer);
uint8_t *ZStdWriter_CompressedData(ZStdWriter *writer);

uint32_t ZStdWriter_crc(ZStdWriter *writer);

void ZStdWriter_handleClear(ZStdWriter *writer);

void ZStdWriter_writeBytes(ZStdWriter *writer, uint8_t *data, uint64_t size);

void ZStdWriter_WriteUint64(ZStdWriter *writer, uint64_t v);
void ZStdWriter_WriteUint32(ZStdWriter *writer, uint32_t v);
void ZStdWriter_WriteUint16(ZStdWriter *writer, uint16_t v);
void ZStdWriter_WriteUint8(ZStdWriter *writer, uint8_t v);
void ZStdWriter_WriteUtstring(ZStdWriter *mcap_writer, UT_string *s);

uint64_t ZStdWriter_WriteSchema(ZStdWriter *writer, Schema *schema);
uint64_t ZStdWriter_WriteChannel(ZStdWriter *writer, Channel *channel);
uint64_t ZStdWriter_WriteChunk(ZStdWriter *writer, Chunk *chunk);
uint64_t ZStdWriter_WriteMessage(ZStdWriter *writer, Message *message);

uint64_t min(uint64_t a, uint64_t b);
uint64_t max(uint64_t a, uint64_t b);
#endif
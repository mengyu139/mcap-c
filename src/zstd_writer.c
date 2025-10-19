#include "zstd_writer.h"
#include "crc32.h"
#include <stdio.h>
#include <stdlib.h>

ZStdWriter *ZStdWriter_Create(uint64_t chunkSize, bool crc) {
  uint32_t *crc32_table = CRC32Table_Create();
  if (!crc32_table) {
    return NULL;
  }
  ZStdWriter *writer = (ZStdWriter *)malloc(sizeof(ZStdWriter));
  writer->zstdContext_ = ZSTD_createCCtx();
  ZSTD_CCtx_setParameter(writer->zstdContext_, ZSTD_c_compressionLevel, 1);

  writer->crcEnabled = crc;
  writer->compressedBuffer_ = ByteVector_Create(chunkSize);
  writer->uncompressedBuffer_ = ByteVector_Create(chunkSize);
  writer->crc32_table = crc32_table;
  ZStdWriter_ResetCRC(writer);

  return writer;
}

void ZStdWriter_ResetCRC(ZStdWriter *writer) { writer->crc_ = 0xffffffff; }

void ZStdWriter_Destroy(ZStdWriter *writer) {
  if (!writer) {
    return;
  }
  if (writer->crc32_table) {
    CRC32Table_Destroy(writer->crc32_table);
  }
  if (writer->zstdContext_) {
    ZSTD_freeCCtx(writer->zstdContext_);
    writer->zstdContext_ = NULL;
  }
  if (writer->uncompressedBuffer_) {
    ByteVector_Destroy(writer->uncompressedBuffer_);
    writer->uncompressedBuffer_ = NULL;
  }
  if (writer->compressedBuffer_) {
    ByteVector_Destroy(writer->compressedBuffer_);
    writer->uncompressedBuffer_ = NULL;
  }
  free(writer);
}

int ZStdWriter_end(ZStdWriter *writer) {
  int dstCapacity =
      ZSTD_compressBound(ByteVector_Size(writer->uncompressedBuffer_));
  ByteVector_Resize(writer->compressedBuffer_, dstCapacity, 0);
  size_t dstSize = ZSTD_compress2(
      writer->zstdContext_, ByteVector_Data(writer->compressedBuffer_),
      dstCapacity, ByteVector_Data(writer->uncompressedBuffer_),
      ByteVector_Size(writer->uncompressedBuffer_));

  if (ZSTD_isError(dstSize)) {
    //  int errCode = ZSTD_getErrorCode(dstSize);
    printf("ZSTD_compress2 failed: %s, ", ZSTD_getErrorName(dstSize));
    return -1;
  }
  ZSTD_CCtx_reset(writer->zstdContext_, ZSTD_reset_session_only);

  ByteVector_Resize(writer->compressedBuffer_, dstSize, 0);
  return 0;
}

bool ZStdWriter_Empty(ZStdWriter *writer) {
  return ByteVector_Empty(writer->compressedBuffer_) &&
         ByteVector_Empty(writer->uncompressedBuffer_);
}

uint8_t *ZStdWriter_Data(ZStdWriter *writer) {
  return writer->uncompressedBuffer_->data;
}

uint64_t ZStdWriter_compressedSize(ZStdWriter *writer) {
  return writer->compressedBuffer_->size;
}

uint8_t *ZStdWriter_CompressedData(ZStdWriter *writer) {
  return writer->compressedBuffer_->data;
}

uint32_t ZStdWriter_crc(ZStdWriter *writer) {
  uint32_t crc32 = 0;
  if (writer->crcEnabled) {
    crc32 = crc32Final(writer->crc_);
  }
  return crc32;
}

void ZStdWriter_Clear(ZStdWriter *writer) {
  if (!writer) {
    return;
  }
  ZStdWriter_handleClear(writer);
  ZStdWriter_ResetCRC(writer);
}

void ZStdWriter_handleClear(ZStdWriter *writer) {
  ByteVector_Clear(writer->compressedBuffer_);
  ByteVector_Clear(writer->uncompressedBuffer_);
}

void ZStdWriter_handleWrite(ZStdWriter *writer, uint8_t *data, uint64_t size) {
  ByteVector_Insert(writer->uncompressedBuffer_, data, size);
}

void ZStdWriter_writeBytes(ZStdWriter *writer, uint8_t *data, uint64_t size) {
  if (!writer) {
    return;
  }
  if (writer->crcEnabled) {
    writer->crc_ = crc32Update(writer->crc32_table, writer->crc_, data, size);
  }

  ZStdWriter_handleWrite(writer, data, size);
}

void ZStdWriter_WriteUint64(ZStdWriter *writer, uint64_t v) {
  ZStdWriter_writeBytes(writer, (uint8_t *)&v, sizeof(v));
}
void ZStdWriter_WriteUint32(ZStdWriter *writer, uint32_t v) {
  ZStdWriter_writeBytes(writer, (uint8_t *)&v, sizeof(v));
}
void ZStdWriter_WriteUint16(ZStdWriter *writer, uint16_t v) {
  ZStdWriter_writeBytes(writer, (uint8_t *)&v, sizeof(v));
}
void ZStdWriter_WriteUint8(ZStdWriter *writer, uint8_t v) {
  ZStdWriter_writeBytes(writer, (uint8_t *)&v, sizeof(v));
}

void ZStdWriter_WriteUtstring(ZStdWriter *writer, UT_string *s) {
  ZStdWriter_WriteUint32(writer, (uint32_t)utstring_len(s));
  ZStdWriter_writeBytes(writer, (uint8_t *)utstring_body(s), utstring_len(s));
}

uint64_t ZStdWriter_WriteSchema(ZStdWriter *writer, Schema *schema) {
  const uint64_t recordSize = /* id */ 2 +
                              /* name */ 4 + utstring_len(schema->name) +
                              /* encoding */ 4 +
                              utstring_len(schema->encoding) +
                              /* data */ 4 + utstring_len(schema->data);

  ZStdWriter_WriteUint8(writer, OPCODE_SCHEMA);
  ZStdWriter_WriteUint64(writer, recordSize);
  ZStdWriter_WriteUint16(writer, schema->id);
  ZStdWriter_WriteUtstring(writer, schema->name);
  ZStdWriter_WriteUtstring(writer, schema->encoding);
  ZStdWriter_WriteUtstring(writer, schema->data);

  return 9 + recordSize;
}

uint64_t ZStdWriter_WriteChannel(ZStdWriter *writer, Channel *channel) {

  const uint32_t metadataSize = 0;
  const uint64_t recordSize = /* id */ 2 +
                              /* topic */ 4 + utstring_len(channel->topic) +
                              /* message_encoding */ 4 +
                              utstring_len(channel->messageEncoding) +
                              /* schema_id */ 2 +
                              /* metadata */ 4 + metadataSize;

  ZStdWriter_WriteUint8(writer, OPCODE_CHANNEL);
  ZStdWriter_WriteUint64(writer, recordSize);
  ZStdWriter_WriteUint16(writer, channel->id);
  ZStdWriter_WriteUint16(writer, channel->schemaId);

  ZStdWriter_WriteUtstring(writer, channel->topic);
  ZStdWriter_WriteUtstring(writer, channel->messageEncoding);

  // for metadata we just write empty for simple.
  ZStdWriter_WriteUint32(writer, 0);
  return 9 + recordSize;
}

uint64_t ZStdWriter_WriteChunk(ZStdWriter *writer, Chunk *chunk) {
  const uint64_t recordSize = 8 + 8 + 8 + 4 + 4 +
                              utstring_len(chunk->compression) + 8 +
                              chunk->compressedSize;

  ZStdWriter_WriteUint8(writer, OPCODE_CHUNK);
  ZStdWriter_WriteUint64(writer, recordSize);
  ZStdWriter_WriteUint64(writer, chunk->messageStartTime);
  ZStdWriter_WriteUint64(writer, chunk->messageEndTime);
  ZStdWriter_WriteUint64(writer, chunk->uncompressedSize);
  ZStdWriter_WriteUint32(writer, chunk->uncompressedCrc);
  ZStdWriter_WriteUtstring(writer, chunk->compression);
  ZStdWriter_WriteUint64(writer, chunk->compressedSize);
  return 9;
}

uint64_t ZStdWriter_WriteMessage(ZStdWriter *writer, Message *message) {
  const uint64_t recordSize = 2 + 4 + 8 + 8 + message->dataSize;

  ZStdWriter_WriteUint8(writer, OPCODE_MESSAGE);
  ZStdWriter_WriteUint64(writer, recordSize);
  ZStdWriter_WriteUint16(writer, message->channelId);
  ZStdWriter_WriteUint32(writer, message->sequence);
  ZStdWriter_WriteUint64(writer, message->logTime);
  ZStdWriter_WriteUint64(writer, message->publishTime);
  ZStdWriter_writeBytes(writer, (uint8_t *)(message->data), message->dataSize);

  return 9 + recordSize;
}

uint64_t min(uint64_t a, uint64_t b) {
  if (a <= b) {
    return a;
  }
  return b;
}
uint64_t max(uint64_t a, uint64_t b) {
  if (a > b) {
    return a;
  }
  return b;
}
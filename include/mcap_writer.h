#ifndef MCAP_WRITER_H
#define MCAP_WRITER_H

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

#include "compression.h"
#include "file_writer.h"
#include "status.h"
#include "types.h"
#include "uthash.h"
#include "zstd_writer.h"
typedef struct {
    SchemaId schemaId;  // 键
    int count;          // 值
    UT_hash_handle hh;  // uthash 必需字段
} SchemasSet;

typedef struct {
    ChannelId channelId;         // 键
    MessageIndex *messageIndex;  // 值
    UT_hash_handle hh;           // uthash 必需字段
} ChannelMessageIndex;

typedef struct {
    uint64_t chunkSize_;
    int opened_;
    enum CompressionType compression_;
    ZStdWriter *ztsdChunk_;
    FileWriter *fileOutput_;

    // do not release
    FileWriter *output_;

    uint64_t uncompressedSize_;

    uint64_t currentChunkStart_;
    uint64_t currentChunkEnd_;

    SchemasSet *writtenSchemas_;
    PointerVector *schemas_;
    PointerVector *channels_;
    PointerVector *chunkIndex_;
    Statistics *statistics_;
    ChannelMessageIndex *currentMessageIndex_;

} McapWriter;

McapWriter *McapWriter_Create();
void McapWriter_Destroy(McapWriter *writer);

Status McapWriter_Open(McapWriter *writer, const char *filename, uint64_t chunk_size);

void McapWriter_terminate(McapWriter *writer);

Status McapWriter_open_filewriter(McapWriter *mcap_writer, FileWriter *file_writer, uint64_t chunk_size);

void McapWriter_WriteArray(FileWriter *file_writer, uint8_t *data, uint64_t size);
void McapWriter_WriteUint64(FileWriter *file_writer, uint64_t v);
void McapWriter_WriteUint32(FileWriter *file_writer, uint32_t v);
void McapWriter_WriteUint16(FileWriter *file_writer, uint16_t v);
void McapWriter_WriteUint8(FileWriter *file_writer, uint8_t v);
void McapWriter_WriteUtstring(FileWriter *file_writer, UT_string *s);

void McapWriter_WriteMagic(FileWriter *file_writer);
uint64_t McapWriter_WriteHeader(FileWriter *file_writer);
uint64_t McapWriter_WriteDataEnd(FileWriter *file_writer, DataEnd dataend);
uint64_t McapWriter_WriteFooter(FileWriter *file_writer, Footer *footer, bool crcEnabled);
uint64_t McapWriter_WriteSchema(FileWriter *file_writer, Schema *schema);

uint64_t McapWriter_WriteChunk(FileWriter *file_writer, Chunk *chunk);

uint64_t McapWriter_WriteChannel(FileWriter *file_writer, Channel *channel);

uint64_t McapWriter_WriteStatistics(FileWriter *file_writer, Statistics *statistics);

uint64_t McapWriter_WriteChunkIndex(FileWriter *file_writer, ChunkIndex *chunkIndex);
uint64_t McapWriter_WriteSummaryOffset(FileWriter *file_writer, SummaryOffset *summaryOffset);

uint64_t McapWriter_WriteMessageIndex(FileWriter *file_writer, MessageIndex *messageIndex);

void McapWriter_AddMessageIndex(McapWriter *mcap_writer, ChannelId channel_id, Timestamp timestamp, ByteOffset byte_offset);

void McapWriter_WriteChunkData(McapWriter *mcap_writer, FileWriter *file_writer, ZStdWriter *zstd_writer);

void McapWriter_Close(McapWriter *writer);
void McapWriter_CloseLastChunk(McapWriter *writer);

void McapWriter_AddSchema(McapWriter *mcap_writer, Schema *schema);
void McapWriter_AddChannel(McapWriter *mcap_writer, Channel *channel);
Status McapWriter_WriteMessage(McapWriter *mcap_writer, Message *message);

void McapWriter_WrittenSchemaAddNewOne(McapWriter *mcap_writer, SchemaId schemaId);

uint64_t McapWriter_getRecordSize(Message *message);

ZStdWriter *McapWriter_getChunkWriter(McapWriter *writer);

#endif  // MCAP_WRITER_H
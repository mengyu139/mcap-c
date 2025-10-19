#ifndef MCAP_TYPES_H
#define MCAP_TYPES_H

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

#include "byte_vector.h"
#include "point_vector.h"
#include "uthash.h"
#include "utstring.h"

enum {
  OPCODE_HEADER = 0x01,
  OPCODE_FOOTER = 0x02,
  OPCODE_SCHEMA = 0x03,
  OPCODE_CHANNEL = 0x04,
  OPCODE_MESSAGE = 0x05,
  OPCODE_CHUNK = 0x06,
  OPCODE_MESSAGE_INDEX = 0x07,
  OPCODE_CHUNK_INDEX = 0x08,
  OPCODE_ATTACHMENT = 0x09,
  OPCODE_ATTACHMENT_INDEX = 0x0A,
  OPCODE_STATISTICS = 0x0B,
  OPCODE_METADATA = 0x0C,
  OPCODE_METADATA_INDEX = 0x0D,
  OPCODE_SUMMARY_OFFSET = 0x0E,
  OPCODE_DATA_END = 0x0F
};

typedef uint64_t Timestamp;
typedef uint64_t ByteOffset;
typedef uint16_t ChannelId;
typedef uint16_t SchemaId;

typedef struct {
  SchemaId id;
  UT_string *name;
  UT_string *encoding;
  UT_string *data;
} Schema;

Schema *Schema_Create();
void Schema_Destroy(Schema *schema);
void Schema_Print(const Schema *schema);
bool Schema_SetName(Schema* schema, const char* name);
bool Schema_SetEncoding(Schema* schema, const char* encoding);
bool Schema_SetData(Schema* schema, const char* data);

Schema * Schema_Copy(Schema *schema);




typedef struct {
  ChannelId channelId;
  uint32_t sequence;
  Timestamp logTime;
  Timestamp publishTime;
  uint64_t dataSize;
  const uint8_t *data;
} Message;

Message *Message_Create();

void Message_Destroy(Message *msg);
void Message_Print(const Message *msg, bool verbose);

typedef struct {
  ChannelId channelId;
  PointerVector *records;
  // std::vector<std::pair<Timestamp, ByteOffset>> records;
} MessageIndex;

//
MessageIndex *MessageIndex_Create(ChannelId channelId);
void MessageIndex_Destroy(MessageIndex *index);
void MessageIndex_AddRecord(MessageIndex *index, Timestamp timestamp,
                            ByteOffset offset);
size_t MessageIndex_Size(const MessageIndex *index);
void MessageIndex_Clear(MessageIndex *index);

typedef struct {
  char *key;         // 字符串键
  char *value;       // 字符串值
  UT_hash_handle hh; // uthash 必需字段
} StringMapEntry;

typedef struct {
  ChannelId id;
  UT_string *topic;
  UT_string *messageEncoding;
  SchemaId schemaId;
} Channel;

Channel *Channel_Create(char *topic, char *messageEncoding, SchemaId schemaId);
void Channel_Destroy(Channel *channel);
bool Channel_SetTopic(Channel *channel, const char *topic);
bool Channel_SetMessageEncoding(Channel *channel, const char *encoding);
void Channel_Print(const Channel *channel, bool verbose);
Channel * Channel_Copy(Channel *channel);

typedef struct {
  uint64_t messageStartTime;
  uint64_t messageEndTime;
  uint64_t uncompressedSize;
  uint32_t uncompressedCrc;
  UT_string *compression;
  uint64_t compressedSize;
  uint8_t *records;
  uint64_t records_len;

} Chunk;

Chunk *Chunk_Create();
void Chunk_Destroy(Chunk *chunk);
bool Chunk_SetCompression(Chunk* chunk, const char* algorithm);

typedef struct {
  ChannelId channelId; // 键
  ByteOffset offset;   // 值
  UT_hash_handle hh;   // uthash 必需字段
} ChannelOffsetEntry;

typedef struct {
  Timestamp messageStartTime;
  Timestamp messageEndTime;
  ByteOffset chunkStartOffset;
  ByteOffset chunkLength;
  ChannelOffsetEntry *messageIndexOffsets;
  ByteOffset messageIndexLength;
  UT_string *compression; // 动态字符串
  ByteOffset compressedSize;
  ByteOffset uncompressedSize;
} ChunkIndex;

ChunkIndex *ChunkIndex_Create();
void ChunkIndex_Destroy(ChunkIndex *chunk);
void ChunkIndex_AddOffset(ChunkIndex *chunk, ChannelId channelId,
                          ByteOffset offset);
ByteOffset ChunkIndex_GetOffset(const ChunkIndex *chunk, ChannelId channelId);
bool ChunkIndex_SetCompression(ChunkIndex *chunk, const char *algorithm);


typedef struct {
  uint8_t groupOpCode;
  ByteOffset groupStart;
  ByteOffset groupLength;
} SummaryOffset;

typedef struct {
  uint32_t dataSectionCrc;
} DataEnd;

typedef struct {
  ByteOffset offset;

} RecordOffset;


typedef struct{
  ByteOffset summaryStart;
  ByteOffset summaryOffsetStart;
  uint32_t summaryCrc;
}Footer;


typedef struct {
  Timestamp timestamp;
  ByteOffset offset;
} TimestampAndByteOffset;

TimestampAndByteOffset *TimestampAndByteOffset_Create(Timestamp timestamp,
                                                      ByteOffset offset);
void TimestampAndByteOffset_Destroy(TimestampAndByteOffset *handle);

typedef struct {
  ChannelId channelId;   // 键
  uint64_t messageCount; // 值
  UT_hash_handle hh;     // uthash 必需字段
} ChannelCounterEntry;

typedef struct {
  uint64_t messageCount;
  uint16_t schemaCount;
  uint32_t channelCount;
  uint32_t attachmentCount;
  uint32_t metadataCount;
  uint32_t chunkCount;
  Timestamp messageStartTime;
  Timestamp messageEndTime;
  ChannelCounterEntry *channelMessageCounts;
  // std::unordered_map<ChannelId, uint64_t> channelMessageCounts;
} Statistics;

Statistics *Statistics_Create();
void Statistics_Destroy(Statistics *statistics);
int Statistics_IncrementMessageCount(Statistics *stats, ChannelId channelId);
int Statistics_InitMessageCount(Statistics *stats, ChannelId channelId);
void Statistics_PrintChannelCounts(Statistics *stats);

static const char SpecVersion = '0';
static const uint8_t Magic[8] = {137, 77, 67, 65, 80, '0', 13, 10}; // "\x89MCAP0\r\n"
static const uint64_t DefaultChunkSize = 1024 * 768;

static const char Profile[] = "ros1";
static const char Library[] = "libmcap";
static const char CompressionString[] = "zstd";

#endif
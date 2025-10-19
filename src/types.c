#include "types.h"
#include <stdio.h>
#include <time.h>

Schema *Schema_Create() {
  Schema *schema = (Schema *)malloc(sizeof(Schema));
  if (!schema)
    return NULL;

  schema->id = 0;
  schema->name = NULL;
  schema->encoding = NULL;
  schema->data = NULL;

  // 初始化UT_string（可选）
  utstring_new(schema->name);
  utstring_new(schema->encoding);
  utstring_new(schema->data);

  if (!schema->name || !schema->encoding || !schema->data) {
    Schema_Destroy(schema); // 如果任一分配失败则清理
    return NULL;
  }

  return schema;
}

void Schema_Destroy(Schema *schema) {
  if (!schema)
    return;

  // 释放所有UT_string
  if (schema->name) {
    utstring_free(schema->name);
    schema->name = NULL;
  }
  if (schema->encoding) {
    utstring_free(schema->encoding);
    schema->encoding = NULL;
  }
  if (schema->data) {
    utstring_free(schema->data);
    schema->data = NULL;
  }

  free(schema);
}

void Schema_Print(const Schema *schema) {
  if (!schema) {
    printf("[Schema] NULL\n");
    return;
  }

  printf("=== Schema ID: %u ===\n", schema->id);
  printf("Name    : %s\n",
         schema->name ? utstring_body(schema->name) : "(null)");
  printf("Encoding: %s\n",
         schema->encoding ? utstring_body(schema->encoding) : "(null)");

  // 截断长数据输出
  const char *data = schema->data ? utstring_body(schema->data) : "(null)";
  printf("Data    : %.40s%s\n", data, strlen(data) > 40 ? "..." : "");
}

bool Schema_SetName(Schema *schema, const char *name) {
  if (!schema || !name)
    return false;

  // 延迟初始化
  if (!schema->name) {
    utstring_new(schema->name);
    if (!schema->name)
      return false;
  }

  utstring_clear(schema->name);
  utstring_printf(schema->name, "%s", name);
  return true;
}

bool Schema_SetEncoding(Schema *schema, const char *encoding) {
  if (!schema || !encoding)
    return false;

  if (!schema->encoding) {
    utstring_new(schema->encoding);
    if (!schema->encoding)
      return false;
  }

  utstring_clear(schema->encoding);
  utstring_printf(schema->encoding, "%s", encoding);
  return true;
}

bool Schema_SetData(Schema *schema, const char *data) {
  if (!schema || !data)
    return false;

  if (!schema->data) {
    utstring_new(schema->data);
    if (!schema->data)
      return false;
  }

  utstring_clear(schema->data);
  utstring_printf(schema->data, "%s", data);
  return true;
}

Message *Message_Create() {
  Message *msg = malloc(sizeof(Message));
  if (!msg)
    return NULL;
  msg->data = NULL;
  return msg;
}

void Message_Destroy(Message *msg) {
  if (!msg)
    return;

  // if (msg->data) {
  //   free((void *)msg->data);
  // }
  free(msg);
}

void Message_Print(const Message *msg, bool verbose) {
  if (!msg) {
    printf("[Message] NULL\n");
    return;
  }

  printf("=== Message ===\n");
  printf("  Channel ID : %u\n", msg->channelId);
  printf("  Sequence   : %u\n", msg->sequence);
  printf("  Log Time   : %ld\n", msg->logTime);
  printf("  Pub Time   : %ld\n", msg->publishTime);

  if (verbose) {
    printf("  Data Size  : %lu bytes\n", msg->dataSize);
    printf("  Data Hex   : ");
    for (uint64_t i = 0; i < (verbose ? msg->dataSize : 0) && i < 16; i++) {
      printf("%02X ", msg->data[i]);
    }
    if (msg->dataSize > 16)
      printf("...");
    printf("\n");
  }
}

Channel *Channel_Create(char *topic, char *messageEncoding, SchemaId schemaId) {
  Channel *channel = (Channel *)malloc(sizeof(Channel));
  if (!channel) {
    return NULL;
  }
  channel->schemaId = schemaId;

  channel->messageEncoding = NULL;
  channel->topic = NULL;

  Channel_SetTopic(channel, topic);
  Channel_SetMessageEncoding(channel, messageEncoding);

  return channel;
}

void Channel_Destroy(Channel *channel) {
  if (!channel) {
    return;
  }
  if (channel->messageEncoding) {
    utstring_free(channel->messageEncoding);
  }
  if (channel->topic) {
    utstring_free(channel->topic);
  }
  free(channel);
}

bool Channel_SetTopic(Channel *channel, const char *topic) {
  if (!channel || !topic)
    return false;

  if (!channel->topic) {
    utstring_new(channel->topic);
    if (!channel->topic)
      return false;
  }
  utstring_clear(channel->topic);
  utstring_printf(channel->topic, "%s", topic);
  return true;
}

bool Channel_SetMessageEncoding(Channel *channel, const char *encoding) {
  if (!channel || !encoding)
    return false;

  if (!channel->messageEncoding) {
    utstring_new(channel->messageEncoding);
    if (!channel->messageEncoding)
      return false;
  }
  utstring_clear(channel->messageEncoding);
  utstring_printf(channel->messageEncoding, "%s", encoding);
  return true;
}

void Channel_Print(const Channel *channel, bool verbose) {
  if (!channel) {
    printf("[Channel] NULL\n");
    return;
  }

  // 基础信息
  printf("=== Channel %d ===\n", channel->id);

  // 安全获取字符串内容
  const char *topic = channel->topic ? utstring_body(channel->topic) : "(null)";
  const char *encoding = channel->messageEncoding
                             ? utstring_body(channel->messageEncoding)
                             : "(null)";

  if (verbose) {
    // 详细模式
    printf("  Topic       : %s (length: %lu)\n", topic,
           utstring_len(channel->topic));
    printf("  Encoding    : %s (length: %lu)\n", encoding,
           utstring_len(channel->messageEncoding));
    printf("  Schema ID   : %d\n", channel->schemaId);
  } else {
    // 简洁模式
    printf("  Topic       : %.20s%s\n", topic, strlen(topic) > 20 ? "..." : "");
    printf("  Encoding    : %s\n", encoding);
  }
}

Statistics *Statistics_Create() {
  Statistics *statistics = (Statistics *)malloc(sizeof(Statistics));
  if (!statistics) {
    return NULL;
  }

  statistics->messageCount = 0;
  statistics->schemaCount = 0;
  statistics->channelCount = 0;
  statistics->attachmentCount = 0;
  statistics->metadataCount = 0;
  statistics->chunkCount = 0;
  statistics->messageStartTime = 0;
  statistics->messageEndTime = 0;

  // 哈希表通过
  // HASH_ADD系列宏​​自动管理底层存储​,只需保证根指针初始化为
  // NULL
  statistics->channelMessageCounts = NULL;

  return statistics;
}

void Statistics_PrintChannelCounts(Statistics *stats) {
  if (!stats || !stats->channelMessageCounts) {
    printf("No channel message counts available\n");
    return;
  }

  printf("=== Channel Message Counts ===\n");
  printf("%-10s | %-12s\n", "ChannelID", "MessageCount");
  printf("----------------------------\n");

  ChannelCounterEntry *entry, *tmp;
  HASH_ITER(hh, stats->channelMessageCounts, entry, tmp) {
    printf("%-10d | %-12lu\n", entry->channelId, entry->messageCount);
  }

  printf("Total channels: %u\n", HASH_COUNT(stats->channelMessageCounts));
}

void Statistics_Destroy(Statistics *statistics) {
  if (!statistics)
    return;

  // 释放通道计数哈希表
  ChannelCounterEntry *entry, *tmp;
  HASH_ITER(hh, statistics->channelMessageCounts, entry, tmp) {
    HASH_DEL(statistics->channelMessageCounts, entry);
    free(entry);
  }

  free(statistics);
}

int Statistics_IncrementMessageCount(Statistics *stats, ChannelId channelId) {
  if (!stats) {
    printf("ERROR! Statistics_IncrementMessageCount channelId:%d  empty "
           "Statistics ptr\n",
           channelId);
    return -1;
  }

  ChannelCounterEntry *entry;
  HASH_FIND(hh, stats->channelMessageCounts, &channelId, sizeof(ChannelId),
            entry);

  if (entry) {
    entry->messageCount++;
  } else {
    printf("ERROR! Statistics_IncrementMessageCount channelId:%d not in "
           "Statistics.channelMessageCounts \n",
           channelId);
    return -1;
  }

  stats->messageCount++; // 增加总消息计数
  return 0;
}

int Statistics_InitMessageCount(Statistics *stats, ChannelId channelId) {
  if (!stats) {
    printf("ERROR, Statistics_InitMessageCount stats ptr is null!\n");
    return -1;
  }

  ChannelCounterEntry *entry = NULL;
  HASH_FIND(hh, stats->channelMessageCounts, &channelId, sizeof(ChannelId),
            entry);

  if (entry) {
    printf("Statistics_InitMessageCount channel id:%d alreay exist, not add \n",
           channelId);
  } else {
    entry = malloc(sizeof(ChannelCounterEntry));
    if (!entry) {
      printf("Statistics_InitMessageCount channel id:%d malloc entry failed \n",
             channelId);
      return -1; // 内存分配失败
    }

    entry->channelId = channelId;
    entry->messageCount = 0;
    HASH_ADD(hh, stats->channelMessageCounts, channelId, sizeof(ChannelId),
             entry);
    printf("Statistics_InitMessageCount channel id:%d add to dict\n",
           channelId);
  }
  return 0;
}

Chunk *Chunk_Create() {
  Chunk *chunk = (Chunk *)malloc(sizeof(Chunk));
  if (!chunk)
    return NULL;

  chunk->records = NULL;
  chunk->compression = NULL;

  utstring_new(chunk->compression);
  utstring_printf(chunk->compression, "%s", CompressionString);

  return chunk;
}

void Chunk_Destroy(Chunk *chunk) {
  if (!chunk) {
    return;
  }
  if (chunk->records) {
    // ByteVector_Destroy(chunk->records);
    free(chunk->records);
    chunk->records = NULL;
  }

  if (chunk->compression) {
    utstring_free(chunk->compression);
  }
  free(chunk);
}

bool Chunk_SetCompression(Chunk *chunk, const char *algorithm) {
  if (!chunk || !algorithm)
    return false;

  // 延迟初始化（如果未初始化）
  if (!chunk->compression) {
    utstring_new(chunk->compression);
    if (!chunk->compression)
      return false; // 内存不足
  }

  // 清空旧内容并写入新值
  utstring_clear(chunk->compression);
  utstring_printf(chunk->compression, "%s", algorithm);
  return true;
}

ChunkIndex *ChunkIndex_Create() {
  ChunkIndex *chunk = (ChunkIndex *)malloc(sizeof(ChunkIndex));
  if (!chunk)
    return NULL;

  memset(chunk, 0, sizeof(ChunkIndex));
  chunk->messageIndexOffsets = NULL;
  chunk->compression = NULL;

  utstring_new(chunk->compression);

  return chunk;
}

void ChunkIndex_Destroy(ChunkIndex *chunk) {
  if (!chunk)
    return;

  // 释放哈希表所有条目
  ChannelOffsetEntry *entry, *tmp;
  HASH_ITER(hh, chunk->messageIndexOffsets, entry, tmp) {
    HASH_DEL(chunk->messageIndexOffsets, entry);
    free(entry);
  }
  if (chunk->compression) {
    utstring_free(chunk->compression);
  }

  free(chunk);
}

void ChunkIndex_AddOffset(ChunkIndex *chunk, ChannelId channelId,
                          ByteOffset offset) {
  ChannelOffsetEntry *entry;
  HASH_FIND(hh, chunk->messageIndexOffsets, &channelId, sizeof(ChannelId),
            entry);

  if (entry) {
    entry->offset = offset;
  } else {
    entry = (ChannelOffsetEntry *)malloc(sizeof(ChannelOffsetEntry));
    if (!entry)
      return; // 内存分配失败

    entry->channelId = channelId;
    entry->offset = offset;
    HASH_ADD(hh, chunk->messageIndexOffsets, channelId, sizeof(ChannelId), entry);
  }
}

ByteOffset ChunkIndex_GetOffset(const ChunkIndex *chunk, ChannelId channelId) {
  ChannelOffsetEntry *entry;
  HASH_FIND(hh, chunk->messageIndexOffsets, &channelId, sizeof(ChannelId),
            entry);
  return entry ? entry->offset : 0;
}

MessageIndex *MessageIndex_Create(ChannelId channelId) {
  MessageIndex *index = malloc(sizeof(MessageIndex));
  if (!index)
    return NULL;

  index->channelId = channelId;
  index->records = pv_create(10);
  if (!index->records) {
    free(index);
    return NULL;
  }
  return index;
}

bool ChunkIndex_SetCompression(ChunkIndex *chunk, const char *algorithm) {
  if (!chunk || !algorithm)
    return false;

  // 延迟初始化（如果未初始化）
  if (!chunk->compression) {
    utstring_new(chunk->compression);
    if (!chunk->compression)
      return false; // 内存不足
  }

  // 清空旧内容并写入新值
  utstring_clear(chunk->compression);
  utstring_printf(chunk->compression, "%s", algorithm);
  return true;
}

void MessageIndex_Destroy(MessageIndex *index) {
  if (!index)
    return;

  if (index->records) {
    for (uint64_t i = 0; i < index->records->size; i++) {
      // free(index->records->data[i]); // 释放每个记录的动态内存
      TimestampAndByteOffset_Destroy(index->records->data[i]);
    }
    pv_free(index->records);
  }
  free(index);
}

TimestampAndByteOffset *TimestampAndByteOffset_Create(Timestamp timestamp,
                                                      ByteOffset offset) {
  TimestampAndByteOffset *handle = malloc(sizeof(TimestampAndByteOffset));
  handle->offset = offset;
  handle->timestamp = timestamp;
  return handle;
}

void TimestampAndByteOffset_Destroy(TimestampAndByteOffset *handle) {
  if (!handle) {
    return;
  }
  free(handle);
}

void MessageIndex_AddRecord(MessageIndex *index, Timestamp timestamp,
                            ByteOffset offset) {
  TimestampAndByteOffset *handle =
      TimestampAndByteOffset_Create(timestamp, offset);

  pv_push_back(index->records, handle);
}

void MessageIndex_Clear(MessageIndex *messageIndex) {
  if (!messageIndex) {
    return;
  }
  int size = pv_size(messageIndex->records);
  for (int i = 0; i < size; i++) {
    void *ptr = pv_at(messageIndex->records, i);
    TimestampAndByteOffset_Destroy((TimestampAndByteOffset *)ptr);
  }

  pv_clear(messageIndex->records);
}

Schema *Schema_Copy(Schema *src) {
  if (!src)
    return NULL;

  Schema *dst = malloc(sizeof(Schema));
  if (!dst)
    return NULL;

  // 2. 拷贝标量字段
  dst->id = src->id;

  // 3. 深拷贝UT_string成员（逐个处理，失败时回滚）
  utstring_new(dst->name);
  utstring_new(dst->encoding);
  utstring_new(dst->data);

  if (!dst->name || !dst->encoding || !dst->data) {
    goto rollback; // 任一分配失败则回滚
  }

  // 复制字符串内容
  if (src->name)
    utstring_printf(dst->name, "%s", utstring_body(src->name));
  if (src->encoding)
    utstring_printf(dst->encoding, "%s", utstring_body(src->encoding));
  if (src->data)
    utstring_printf(dst->data, "%s", utstring_body(src->data));

  return dst;

rollback:
  // 清理已分配的资源
  if (dst->name)
    utstring_free(dst->name);
  if (dst->encoding)
    utstring_free(dst->encoding);
  if (dst->data)
    utstring_free(dst->data);
  free(dst);
  return NULL;
}

Channel *Channel_Copy(Channel *src) {
  if (!src)
    return NULL;

  // 1. 分配新结构体
  Channel *dst = malloc(sizeof(Channel));
  if (!dst)
    return NULL;

  // 2. 拷贝标量字段
  dst->id = src->id;
  dst->schemaId = src->schemaId;

  // 3. 初始化UT_string（全部置NULL，失败时回滚）
  dst->topic = NULL;
  dst->messageEncoding = NULL;

  // 4. 深拷贝topic
  if (src->topic) {
    utstring_new(dst->topic);
    if (!dst->topic)
      goto rollback;
    utstring_printf(dst->topic, "%s", utstring_body(src->topic));
  }

  // 5. 深拷贝messageEncoding
  if (src->messageEncoding) {
    utstring_new(dst->messageEncoding);
    if (!dst->messageEncoding)
      goto rollback;
    utstring_printf(dst->messageEncoding, "%s",
                    utstring_body(src->messageEncoding));
  }

  return dst;

rollback:
  // 回滚已分配的资源
  if (dst->topic)
    utstring_free(dst->topic);
  if (dst->messageEncoding)
    utstring_free(dst->messageEncoding);
  free(dst);
  return NULL;
}
#include "mcap_writer.h"
#include "types.h"
#include <math.h>

uint64_t McapWriter_WriteDataEnd(FileWriter *file_writer, DataEnd dataEnd) {
  const uint64_t recordSize = /* data_section_crc */ 4;

  McapWriter_WriteUint8(file_writer, OPCODE_DATA_END);
  McapWriter_WriteUint64(file_writer, recordSize);
  McapWriter_WriteUint32(file_writer, dataEnd.dataSectionCrc);

  return 9 + recordSize;
}

void McapWriter_WriteMagic(FileWriter *file_writer) {
  McapWriter_WriteArray(file_writer, (uint8_t *)Magic, sizeof(Magic));
}

uint64_t McapWriter_WriteHeader(FileWriter *file_writer) {
  const uint64_t recordSize = 4 + strlen(Profile) + 4 + strlen(Library);

  McapWriter_WriteUint8(file_writer, OPCODE_HEADER);
  McapWriter_WriteUint64(file_writer, recordSize);

  McapWriter_WriteUint32(file_writer, (uint32_t)strlen(Profile));
  McapWriter_WriteArray(file_writer, (uint8_t *)Profile, strlen(Profile));

  McapWriter_WriteUint32(file_writer, (uint32_t)strlen(Library));
  McapWriter_WriteArray(file_writer, (uint8_t *)Library, strlen(Library));

  return 9 + recordSize;
}

uint64_t McapWriter_WriteChunk(FileWriter *output, Chunk *chunk) {
  const uint64_t recordSize = 8 + 8 + 8 + 4 + 4 +
                              utstring_len(chunk->compression) + 8 +
                              chunk->compressedSize;

  // printf("McapWriter_WriteChunk, recordSize: %d, compressionString size: %d,
  // "
  //        "compressedSize size: %d\n",
  //        recordSize, utstring_len(chunk->compression),
  //        chunk->compressedSize);

  McapWriter_WriteUint8(output, OPCODE_CHUNK);
  McapWriter_WriteUint64(output, recordSize);
  McapWriter_WriteUint64(output, chunk->messageStartTime);
  McapWriter_WriteUint64(output, chunk->messageEndTime);
  McapWriter_WriteUint64(output, chunk->uncompressedSize);
  McapWriter_WriteUint32(output, chunk->uncompressedCrc);
  McapWriter_WriteUtstring(output, chunk->compression);
  McapWriter_WriteUint64(output, chunk->compressedSize);
  McapWriter_WriteArray(output, chunk->records, chunk->compressedSize);
  FileWriter_Flush(output);
  return 9;
}

uint64_t McapWriter_WriteFooter(FileWriter *file_writer, Footer *footer,
                                bool crcEnabled) {
  const uint64_t recordSize = /* summary_start */ 8 +
                              /* summary_offset_start */ 8 +
                              /* summary_crc */ 4;

  McapWriter_WriteUint8(file_writer, OPCODE_FOOTER);
  McapWriter_WriteUint64(file_writer, recordSize);
  McapWriter_WriteUint64(file_writer, footer->summaryStart);
  McapWriter_WriteUint64(file_writer, footer->summaryOffsetStart);

  uint32_t summaryCrc = 0;
  if (crcEnabled) {
    summaryCrc = FileWriter_Crc(file_writer);
  }

  McapWriter_WriteUint32(file_writer, summaryCrc);
  return 9 + recordSize;
}

uint64_t McapWriter_WriteSchema(FileWriter *file_writer, Schema *schema) {
  const uint64_t recordSize = /* id */ 2 +
                              /* name */ 4 + utstring_len(schema->name) +
                              /* encoding */ 4 +
                              utstring_len(schema->encoding) +
                              /* data */ 4 + utstring_len(schema->data);

  // printf("McapWriter_WriteSchema recordSize:%d, schema->name size:%d, "
  //        "schema->encoding size:%d, schema->data size:%d \n",
  //        recordSize, utstring_len(schema->name),
  //        utstring_len(schema->encoding), utstring_len(schema->data));

  McapWriter_WriteUint8(file_writer, OPCODE_SCHEMA);
  McapWriter_WriteUint64(file_writer, recordSize);
  McapWriter_WriteUint16(file_writer, schema->id);
  McapWriter_WriteUtstring(file_writer, schema->name);
  McapWriter_WriteUtstring(file_writer, schema->encoding);
  McapWriter_WriteUtstring(file_writer, schema->data);

  return 9 + recordSize;
}

uint64_t McapWriter_WriteChannel(FileWriter *file_writer, Channel *channel) {

  const uint32_t metadataSize = 0;
  const uint64_t recordSize = /* id */ 2 +
                              /* topic */ 4 + utstring_len(channel->topic) +
                              /* message_encoding */ 4 +
                              utstring_len(channel->messageEncoding) +
                              /* schema_id */ 2 +
                              /* metadata */ 4 + metadataSize;

  McapWriter_WriteUint8(file_writer, OPCODE_CHANNEL);
  McapWriter_WriteUint64(file_writer, recordSize);
  McapWriter_WriteUint16(file_writer, channel->id);
  McapWriter_WriteUint16(file_writer, channel->schemaId);

  McapWriter_WriteUtstring(file_writer, channel->topic);
  McapWriter_WriteUtstring(file_writer, channel->messageEncoding);

  // for metadata we just write empty for simple.
  McapWriter_WriteUint32(file_writer, 0);
  return 9 + recordSize;
}

uint64_t McapWriter_WriteStatistics(FileWriter *file_writer,
                                    Statistics *statistics) {

  const uint32_t channelMessageCountsSize =
      (uint32_t)(HASH_COUNT(statistics->channelMessageCounts)) * 10;
  const uint64_t recordSize = /* message_count */ 8 +
                              /* schema_count */ 2 +
                              /* channel_count */ 4 +
                              /* attachment_count */ 4 +
                              /* metadata_count */ 4 +
                              /* chunk_count */ 4 +
                              /* message_start_time */ 8 +
                              /* message_end_time */ 8 +
                              /* channel_message_counts */ 4 +
                              channelMessageCountsSize;

  McapWriter_WriteUint8(file_writer, OPCODE_STATISTICS);
  McapWriter_WriteUint64(file_writer, recordSize);
  McapWriter_WriteUint64(file_writer, statistics->messageCount);
  McapWriter_WriteUint16(file_writer, statistics->schemaCount);
  McapWriter_WriteUint32(file_writer, statistics->channelCount);
  McapWriter_WriteUint32(file_writer, statistics->attachmentCount);
  McapWriter_WriteUint32(file_writer, statistics->metadataCount);
  McapWriter_WriteUint32(file_writer, statistics->chunkCount);
  McapWriter_WriteUint64(file_writer, statistics->messageStartTime);
  McapWriter_WriteUint64(file_writer, statistics->messageEndTime);
  McapWriter_WriteUint32(file_writer, channelMessageCountsSize);

  ChannelCounterEntry *entry, *tmp;
  HASH_ITER(hh, statistics->channelMessageCounts, entry, tmp) {
    // printf("  Channel %d: %lu messages\n", entry->channelId,
    //        entry->messageCount);
    McapWriter_WriteUint16(file_writer, entry->channelId);
    McapWriter_WriteUint64(file_writer, entry->messageCount);
  }

  return 9 + recordSize;
}

uint64_t McapWriter_WriteChunkIndex(FileWriter *file_writer,
                                    ChunkIndex *chunkIndex) {
  const uint32_t messageIndexOffsetsSize =
      (uint32_t)(HASH_COUNT(chunkIndex->messageIndexOffsets)) * 10;
  const uint64_t recordSize =
      /* start_time */ 8 +
      /* end_time */ 8 +
      /* chunk_start_offset */ 8 +
      /* chunk_length */ 8 +
      /* message_index_offsets */ 4 + messageIndexOffsetsSize +
      /* message_index_length */ 8 +
      /* compression */ 4 + utstring_len(chunkIndex->compression) +
      /* compressed_size */ 8 +
      /* uncompressed_size */ 8;

  McapWriter_WriteUint8(file_writer, OPCODE_CHUNK_INDEX);
  McapWriter_WriteUint64(file_writer, recordSize);
  McapWriter_WriteUint64(file_writer, chunkIndex->messageStartTime);
  McapWriter_WriteUint64(file_writer, chunkIndex->messageEndTime);
  McapWriter_WriteUint64(file_writer, chunkIndex->chunkStartOffset);
  McapWriter_WriteUint64(file_writer, chunkIndex->chunkLength);
  McapWriter_WriteUint32(file_writer, messageIndexOffsetsSize);

  ChannelOffsetEntry *entry, *tmp;
  HASH_ITER(hh, chunkIndex->messageIndexOffsets, entry, tmp) {
    // printf("Channel ID: %u\n", entry->channelId);

    // McapWriter_WriteSchema(fileOutput, schema);
    McapWriter_WriteUint16(file_writer, entry->channelId);
    McapWriter_WriteUint64(file_writer, entry->offset);
  }

  McapWriter_WriteUint64(file_writer, chunkIndex->messageIndexLength);
  McapWriter_WriteUtstring(file_writer, chunkIndex->compression);
  McapWriter_WriteUint64(file_writer, chunkIndex->compressedSize);
  McapWriter_WriteUint64(file_writer, chunkIndex->uncompressedSize);

  return 9 + recordSize;
}

uint64_t McapWriter_WriteSummaryOffset(FileWriter *file_writer,
                                       SummaryOffset *summaryOffset) {
  const uint64_t recordSize = /* group_opcode */ 1 +
                              /* group_start */ 8 +
                              /* group_length */ 8;

  McapWriter_WriteUint8(file_writer, OPCODE_SUMMARY_OFFSET);
  McapWriter_WriteUint64(file_writer, recordSize);
  McapWriter_WriteUint8(file_writer, summaryOffset->groupOpCode);
  McapWriter_WriteUint64(file_writer, summaryOffset->groupStart);
  McapWriter_WriteUint64(file_writer, summaryOffset->groupLength);

  return 9 + recordSize;
}

uint64_t McapWriter_WriteMessageIndex(FileWriter *file_writer,
                                      MessageIndex *messageIndex) {

  const uint32_t recordsSize = (uint32_t)(pv_size(messageIndex->records)) * 16;
  const uint64_t recordSize = 2 + 4 + recordsSize;

  McapWriter_WriteUint8(file_writer, OPCODE_MESSAGE_INDEX);
  McapWriter_WriteUint64(file_writer, recordSize);
  McapWriter_WriteUint16(file_writer, messageIndex->channelId);
  McapWriter_WriteUint64(file_writer, recordSize);

  uint64_t size = pv_size(messageIndex->records);
  for (uint64_t i = 0; i < size; i++) {
    void *record = pv_at(messageIndex->records, i);
    McapWriter_WriteUint64(file_writer,
                           ((TimestampAndByteOffset *)record)->timestamp);
    McapWriter_WriteUint64(file_writer,
                           ((TimestampAndByteOffset *)record)->offset);
  }

  return 9 + recordSize;
}
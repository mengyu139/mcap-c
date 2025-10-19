#include "mcap_writer.h"
#include "types.h"
#include <math.h>

Status McapWriter_open_filewriter(McapWriter *mcap_writer,
                                  FileWriter *file_writer,
                                  uint64_t chunk_size) {
  mcap_writer->opened_ = true;
  mcap_writer->chunkSize_ = chunk_size;
  mcap_writer->compression_ = CompressionZstd;
  mcap_writer->ztsdChunk_ = ZStdWriter_Create(chunk_size, true);

  mcap_writer->ztsdChunk_->crcEnabled = true;
  ZStdWriter_ResetCRC(mcap_writer->ztsdChunk_);

  file_writer->crcEnabled = true;
  mcap_writer->output_ = file_writer;

  McapWriter_WriteMagic(file_writer);
  McapWriter_WriteHeader(file_writer);
  return StatusStruct_default();
}

ZStdWriter *McapWriter_getChunkWriter(McapWriter *mcap_writer) {
  return mcap_writer->ztsdChunk_;
}

void McapWriter_CloseLastChunk(McapWriter *mcap_writer) {
  if (!mcap_writer->opened_ || !mcap_writer->output_) {
    printf("McapWriter_CloseLastChunk, mcap_writer not opened or output_ is "
           "null \n");
    return;
  }

  ZStdWriter *chunkWriter = McapWriter_getChunkWriter(mcap_writer);
  FileWriter *fileOutput = mcap_writer->output_;

  if (chunkWriter && !ZStdWriter_Empty(chunkWriter)) {
    // printf(
    //     "McapWriter_CloseLastChunk, ZStdWriter not Empty, write last chunk
    //     \n");
    McapWriter_WriteChunkData(mcap_writer, fileOutput, chunkWriter);
  }
}

void McapWriter_AddMessageIndex(McapWriter *mcap_writer, ChannelId channelId,
                                Timestamp timestamp, ByteOffset byte_offset) {

  if (!mcap_writer)
    return;

  ChannelMessageIndex *hashEntry;
  HASH_FIND(hh, mcap_writer->currentMessageIndex_, &channelId,
            sizeof(ChannelId), hashEntry);
  if (!hashEntry) {
    hashEntry = malloc(sizeof(ChannelMessageIndex));
    if (!hashEntry)
      return;

    hashEntry->channelId = channelId;
    hashEntry->messageIndex = MessageIndex_Create(channelId);
    if (!hashEntry->messageIndex) {
      return;
    }
    MessageIndex_AddRecord(hashEntry->messageIndex, timestamp, byte_offset);

    HASH_ADD(hh, mcap_writer->currentMessageIndex_, channelId,
             sizeof(ChannelId), hashEntry);
  } else {
    MessageIndex_AddRecord(hashEntry->messageIndex, timestamp, byte_offset);
  }
}

void McapWriter_WriteChunkData(McapWriter *mcap_writer, FileWriter *output,
                               ZStdWriter *chunkData) {
  // Both LZ4 and ZSTD recommend ~1KB as the minimum size for compressed data
  uint64_t MIN_COMPRESSION_SIZE = 1024;
  // Throw away any compression results that save less than 2% of the original
  // size
  double MIN_COMPRESSION_RATIO = 1.02;

  // enum CompressionType compression = CompressionNone;
  const uint64_t uncompressedSize = mcap_writer->uncompressedSize_;
  uint64_t compressedSize = uncompressedSize;
  const uint8_t *compressedData = ZStdWriter_Data(chunkData);

  bool forceCompression = true;
  if (forceCompression || uncompressedSize >= MIN_COMPRESSION_SIZE) {
    // printf("McapWriter_WriteChunkData forceCompression or uncompressedSize >=
    // "
    //        "%d \n", MIN_COMPRESSION_SIZE);
    // Flush any in-progress compression stream
    ZStdWriter_end(chunkData);

    // Only use the compressed data if it is materially smaller than the
    // uncompressed data
    const double compressionRatio =
        (double)(uncompressedSize) /
        (double)(ZStdWriter_compressedSize(chunkData));
    if (forceCompression || compressionRatio >= MIN_COMPRESSION_RATIO) {
      // compression = mcap_writer->compression_;
      compressedSize = ZStdWriter_compressedSize(chunkData);
      compressedData = ZStdWriter_CompressedData(chunkData);
    }
  }

  //   const auto compressionStr = internal::CompressionString(compression);
  const uint32_t uncompressedCrc = ZStdWriter_crc(chunkData);

  // Write the chunk
  const uint64_t chunkStartOffset = FileWriter_Size(output);
  Chunk *chunk = Chunk_Create();
  chunk->messageStartTime = mcap_writer->currentChunkStart_;
  chunk->messageEndTime = mcap_writer->currentChunkEnd_;
  chunk->uncompressedSize = uncompressedSize;
  chunk->uncompressedCrc = uncompressedCrc;
  // chunk.compression = CompressionString;
  Chunk_SetCompression(chunk, CompressionString);
  chunk->compressedSize = compressedSize;
  chunk->records = (uint8_t *)compressedData;
  chunk->records_len = compressedSize;

  McapWriter_WriteChunk(output, chunk);

  // ATTENTION! we do not hope chunk manage lifestype of records, so we clear it
  // once used.
  chunk->records = NULL;
  Chunk_Destroy(chunk);

  const uint64_t chunkLength = FileWriter_Size(output) - chunkStartOffset;
  bool noChunkIndex = false;
  if (!noChunkIndex) {
    // Create a chunk index record
    ChunkIndex *chunkIndexRecord = ChunkIndex_Create();
    pv_push_back(mcap_writer->chunkIndex_, chunkIndexRecord);

    const uint64_t messageIndexOffset = FileWriter_Size(output);
    bool noMessageIndex = false;
    if (!noMessageIndex) {

      ChannelMessageIndex *channelMessageIndexEntry, *tmp;
      // Write the message index records
      HASH_ITER(hh, mcap_writer->currentMessageIndex_, channelMessageIndexEntry,
                tmp) {

        MessageIndex *messageIndex = channelMessageIndexEntry->messageIndex;
        ChannelId channelId = channelMessageIndexEntry->channelId;
        // currentMessageIndex_ contains entries for every channel ever seen,
        // not just in this chunk. Only write message index records for channels
        // with messages in this chunk.
        if (pv_size(messageIndex->records) > 0) {

          ChunkIndex_AddOffset(chunkIndexRecord, channelId,
                               FileWriter_Size(output));
          McapWriter_WriteMessageIndex(output, messageIndex);

          // reset this message index for the next chunk. This allows us to
          // re-use allocations vs. the alternative strategy of allocating a
          // fresh set of MessageIndex objects per chunk.

          // ATTENTION! todo: free record tiems and then clear the vector
          MessageIndex_Clear(messageIndex);
        }
      }
    }

    const uint64_t messageIndexLength =
        FileWriter_Size(output) - messageIndexOffset;

    // Fill in the newly created chunk index record. This will be written into
    // the summary section when close() is called. Note that currentChunkStart_
    // may still be initialized to MaxTime if this chunk does not
    // contain any messages.
    chunkIndexRecord->messageStartTime =
        mcap_writer->currentChunkStart_ == UINT64_MAX
            ? 0
            : mcap_writer->currentChunkStart_;
    chunkIndexRecord->messageEndTime = mcap_writer->currentChunkEnd_;
    chunkIndexRecord->chunkStartOffset = chunkStartOffset;
    chunkIndexRecord->chunkLength = chunkLength;
    chunkIndexRecord->messageIndexLength = messageIndexLength;
    ChunkIndex_SetCompression(chunkIndexRecord, CompressionString);
    chunkIndexRecord->compressedSize = compressedSize;
    chunkIndexRecord->uncompressedSize = uncompressedSize;
  }

  // Reset uncompressedSize and start/end times for the next chunk
  mcap_writer->uncompressedSize_ = 0;
  mcap_writer->currentChunkStart_ = UINT64_MAX;
  mcap_writer->currentChunkEnd_ = 0;

  // Update statistics
  mcap_writer->statistics_->chunkCount += 1;

  // Reset the chunk writer
  ZStdWriter_Clear(chunkData);
}

void McapWriter_WrittenSchemaAddNewOne(McapWriter *mcap_writer,
                                       SchemaId schemaId) {
  SchemasSet *entry;
  HASH_FIND(hh, mcap_writer->writtenSchemas_, &schemaId, sizeof(schemaId),
            entry);

  if (entry) {
  } else {
    entry = (SchemasSet *)malloc(sizeof(SchemasSet));
    if (!entry)
      return; // 内存分配失败

    entry->schemaId = schemaId;
    entry->count = 1;
    HASH_ADD(hh, mcap_writer->writtenSchemas_, schemaId, sizeof(SchemaId),
             entry);
  }
}

uint64_t McapWriter_getRecordSize(Message *message) {
  return 2 + 4 + 8 + 8 + message->dataSize;
}
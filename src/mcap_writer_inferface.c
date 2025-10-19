#include "mcap_writer.h"
#include "status.h"
#include "types.h"
#include "zstd_writer.h"
#include <stdio.h>
#include <string.h>

Status McapWriter_Open(McapWriter *mcap_writer, const char *filename,
                       uint64_t chunk_size) {
  Status status = StatusStruct_default();
  if (!mcap_writer) {
    printf("mcap_writer is empty \n");
    status.code = EmptyPointer;
    return status;
  }

  McapWriter_Close(mcap_writer);

  FileWriter *file_writer = FileWriter_Create();
  mcap_writer->fileOutput_ = file_writer;
  Status open_file_status = FileWriter_Open(mcap_writer->fileOutput_, filename);
  if (!Status_ok(open_file_status)) {
    printf("FileWriter_Open failed, filename: %s \n", filename);
    return status;
  }

  Status status2 =
      McapWriter_open_filewriter(mcap_writer, file_writer, chunk_size);
  if (!Status_ok(status2)) {
    printf("McapWriter_open_filewriter failed\n");
    return status2;
  }

  status.code = Success;
  return status;
}

McapWriter *McapWriter_Create() {
  McapWriter *writer = (McapWriter *)malloc(sizeof(McapWriter));
  if (!writer) {
    return NULL;
  }
  writer->opened_ = false;
  writer->compression_ = CompressionZstd;
  writer->ztsdChunk_ = NULL;
  writer->output_ = NULL;
  writer->fileOutput_ = NULL;
  writer->uncompressedSize_ = 0;
  writer->writtenSchemas_ = NULL;
  writer->schemas_ = pv_create(10);
  writer->channels_ = pv_create(10);
  writer->chunkIndex_ = pv_create(10);
  writer->statistics_ = Statistics_Create();
  writer->currentMessageIndex_ = NULL;
  writer->currentChunkStart_ = UINT64_MAX;
  writer->currentChunkEnd_ = 0;
  return writer;
}

void McapWriter_Destroy(McapWriter *writer) {
  if (!writer) {
    return;
  }

  McapWriter_Close(writer);

  if (writer->currentMessageIndex_) {
    ChannelMessageIndex *entry, *tmp;
    HASH_ITER(hh, writer->currentMessageIndex_, entry, tmp) {
      if (!entry) {
        continue;
      }
      if (entry->messageIndex) {
        MessageIndex_Destroy(entry->messageIndex);
      }
      HASH_DEL(writer->currentMessageIndex_, entry);
      free(entry);
    }
  }

  if (writer->schemas_) {
    int size = pv_size(writer->schemas_);
    for (int i = 0; i < size; i++) {
      void *schema = pv_at(writer->schemas_, i);
      if (schema) {
        Schema_Destroy((Schema *)schema);
      }
    }
    pv_free(writer->schemas_);
  }

  if (writer->channels_) {
    int size = pv_size(writer->channels_);
    for (int i = 0; i < size; i++) {
      void *channel = pv_at(writer->channels_, i);
      if (channel) {
        Channel_Destroy((Channel *)channel);
      }
    }
    pv_free(writer->channels_);
  }

  if (writer->chunkIndex_) {
    int size = pv_size(writer->chunkIndex_);
    for (int i = 0; i < size; i++) {
      void *chunkIndex = pv_at(writer->chunkIndex_, i);
      if (chunkIndex) {
        ChunkIndex_Destroy((ChunkIndex *)chunkIndex);
      }
    }
    pv_free(writer->chunkIndex_);
  }

  if (writer->statistics_) {
    Statistics_Destroy(writer->statistics_);
  }

  if (writer->writtenSchemas_) {
    SchemasSet *entry, *tmp;
    HASH_ITER(hh, writer->writtenSchemas_, entry, tmp) {
      HASH_DEL(writer->writtenSchemas_, entry);
      free(entry);
    }
  }

  if (writer->ztsdChunk_) {
    ZStdWriter_Destroy(writer->ztsdChunk_);
    // printf("writer->ztsdChunk_ free ... \n");
  }
  writer->writtenSchemas_ = NULL;

  if (writer->fileOutput_) {
    FileWriter_Destroy(writer->fileOutput_);
  }
  free(writer);
}

void McapWriter_Close(McapWriter *mcap_writer) {
  if (!mcap_writer->opened_ || !mcap_writer->output_) {
    return;
  }

  McapWriter_CloseLastChunk(mcap_writer);

  FileWriter *fileOutput = mcap_writer->output_;
  // FileWriter_Write(FileWriter * file_writer, uint8_t * data, uint64_t size)
  DataEnd dataEnd;
  dataEnd.dataSectionCrc = FileWriter_Crc(fileOutput);
  McapWriter_WriteDataEnd(fileOutput, dataEnd);

  bool noSummaryCRC = false;
  if (!noSummaryCRC) {
    fileOutput->crcEnabled = true;
    FileWriter_ResetCrc(fileOutput);
  }

  ByteOffset summaryStart = 0;
  ByteOffset summaryOffsetStart = 0;

  bool noSummary = false;
  if (!noSummary) {
    summaryStart = FileWriter_Size(fileOutput);
    ByteOffset schemaStart = FileWriter_Size(fileOutput);

    bool noRepeatedSchemas = false;
    if (!noRepeatedSchemas) {
      // printf("mcap_writer->writtenSchemas_ size: %d \n",
      //        HASH_COUNT(mcap_writer->writtenSchemas_));
      // Write all schema records
      SchemasSet *entry, *tmp;
      HASH_ITER(hh, mcap_writer->writtenSchemas_, entry, tmp) {
        // printf("Schema ID: %u\n", entry->schemaId);
        Schema *schema = pv_at(mcap_writer->schemas_, entry->schemaId - 1);
        if (!schema) {
          continue;
        }
        McapWriter_WriteSchema(fileOutput, schema);
      }
    }

    ByteOffset channelStart = FileWriter_Size(fileOutput);
    bool noRepeatedChannels = false;
    if (!noRepeatedChannels) {
      // Write all channel records, but only if they appeared in this file
      int channel_size = pv_size(mcap_writer->channels_);
      for (int i = 0; i < channel_size; i++) {
        void *channel = pv_at(mcap_writer->channels_, i);
        if (!channel) {
          continue;
        }

        ChannelCounterEntry *entry = NULL;
        HASH_FIND(hh, mcap_writer->statistics_->channelMessageCounts,
                  &(((Channel *)channel)->id), sizeof(ChannelId), entry);
        if (entry) {
          McapWriter_WriteChannel(fileOutput, channel);
        }
      }
    }

    ByteOffset statisticsStart = FileWriter_Size(fileOutput);
    bool noStatistics = false;
    if (!noStatistics) {
      // Write the statistics record
      McapWriter_WriteStatistics(fileOutput,
                                 mcap_writer->statistics_);
    }

    ByteOffset chunkIndexStart = FileWriter_Size(fileOutput);
    bool noChunkIndex = false;
    if (!noChunkIndex) {
      // Write chunk index records
      int chunkIndexSize = pv_size(mcap_writer->chunkIndex_);
      for (int i = 0; i < chunkIndexSize; i++) {
        void *chunkIndex = pv_at(mcap_writer->chunkIndex_, i);
        if (!chunkIndex) {
          continue;
        }
        McapWriter_WriteChunkIndex(fileOutput,
                                   (ChunkIndex *)chunkIndex);
        // printf("McapWriter_Close  McapWriter_WriteChunkIndex\n");
      }
    }

    ByteOffset attachmentIndexStart = FileWriter_Size(fileOutput);
    // bool noAttachmentIndex = true;
    // bool noMetadataIndex = true;
    bool noSummaryOffsets = false;

    if (!noSummaryOffsets) {
      // Write summary offset records
      summaryOffsetStart = FileWriter_Size(fileOutput);
      if (!noRepeatedSchemas && HASH_COUNT(mcap_writer->writtenSchemas_) > 0) {

        SummaryOffset summaryOffset =
            (SummaryOffset){.groupOpCode = OPCODE_SCHEMA,
                            .groupStart = schemaStart,
                            .groupLength = channelStart - schemaStart};

        McapWriter_WriteSummaryOffset(fileOutput, &summaryOffset);
      }
      if (!noRepeatedChannels && !pv_empty(mcap_writer->channels_)) {

        SummaryOffset summaryOffset =
            (SummaryOffset){.groupOpCode = OPCODE_CHANNEL,
                            .groupStart = channelStart,
                            .groupLength = statisticsStart - channelStart};
        McapWriter_WriteSummaryOffset(fileOutput, &summaryOffset);
      }

      if (!noStatistics) {
        SummaryOffset summaryOffset =
            (SummaryOffset){.groupOpCode = OPCODE_STATISTICS,
                            .groupStart = statisticsStart,
                            .groupLength = chunkIndexStart - statisticsStart};
        McapWriter_WriteSummaryOffset(fileOutput, &summaryOffset);
      }

      if (!noChunkIndex && !pv_empty(mcap_writer->chunkIndex_)) {
        SummaryOffset summaryOffset = (SummaryOffset){
            .groupOpCode = OPCODE_CHUNK_INDEX,
            .groupStart = chunkIndexStart,
            .groupLength = attachmentIndexStart - chunkIndexStart};

        McapWriter_WriteSummaryOffset(fileOutput, &summaryOffset);
      }
    }
  }

  Footer footer;
  footer.summaryStart = summaryStart;
  footer.summaryOffsetStart = summaryOffsetStart;

  McapWriter_WriteFooter(fileOutput, &footer, !noSummaryCRC);
  McapWriter_WriteMagic(fileOutput);

  FileWriter_End(fileOutput);

  McapWriter_terminate(mcap_writer);
}

void McapWriter_terminate(McapWriter *writer) {
  writer->output_ = NULL;
  writer->opened_ = false;
}

void McapWriter_AddSchema(McapWriter *mcap_writer, Schema *schema) {
  Schema *new_schema = Schema_Copy(schema);
  new_schema->id = (uint16_t)(pv_size(mcap_writer->schemas_) + 1);
  pv_push_back(mcap_writer->schemas_, (void *)new_schema);
  schema->id = new_schema->id;
}

void McapWriter_AddChannel(McapWriter *mcap_writer, Channel *channel) {
  Channel *new_channel = Channel_Copy(channel);
  new_channel->id = (uint16_t)(pv_size(mcap_writer->channels_) + 1);
  pv_push_back(mcap_writer->channels_, (void *)new_channel);
  // printf("McapWriter_AddChannel new channel id: %d\n", new_channel->id);
  channel->id = new_channel->id;
}

Status McapWriter_WriteMessage(McapWriter *mcap_writer, Message *message) {
  Status status = StatusStruct_default();

  if (!mcap_writer) {
    status.code = EmptyPointer;
    printf("McapWriter_WriteMessage EmptyPointer\n");
    return status;
  }

  if (!mcap_writer->output_) {
    status.code = NotOpen;
    printf("McapWriter_WriteMessage NotOpen\n");
    return status;
  }

  ZStdWriter *output = McapWriter_getChunkWriter(mcap_writer);

  // ChannelCounterEntry *channelMessageCounts =
  //     mcap_writer->statistics_->channelMessageCounts;

  ChannelCounterEntry *entry = NULL;

  HASH_FIND(hh, mcap_writer->statistics_->channelMessageCounts,
            &(message->channelId), sizeof(ChannelId), entry);
  if (!entry) {
    printf("McapWriter_WriteMessage,  Write out Channel if we have not yet "
           "done so \n");

    // Write out Channel if we have not yet done so
    const ChannelId channelIndex = message->channelId - 1;
    if (channelIndex >= pv_size(mcap_writer->channels_)) {
      printf("Error McapWriter_WriteMessage,  channelIndex >= "
             "mcap_writer->channels_ size \n");
      status.code = InvalidChannelId;
      return status;
    }

    void *channel_ptr = pv_at(mcap_writer->channels_, channelIndex);
    if (!channel_ptr) {
      status.code = EmptyPointer;
      printf("Error McapWriter_WriteMessage,  empty channel_ptr \n");
      return status;
    }
    Channel *channel = (Channel *)channel_ptr;
    // printf("McapWriter_WriteMessage,  channel schemaId:%d \n",
    //        channel->schemaId);

    // Check if the Schema record needs to be written
    bool writtenSchemasNotFound = false;

    SchemasSet *schema_set_entry;

    HASH_FIND(hh, mcap_writer->writtenSchemas_, &(channel->schemaId), sizeof(SchemaId),
                  schema_set_entry);
    if (!schema_set_entry) {
      writtenSchemasNotFound = true;
    }

    if ((channel->schemaId != 0) && writtenSchemasNotFound) {
      const SchemaId schemaIndex = channel->schemaId - 1;
      if (schemaIndex >= pv_size(mcap_writer->schemas_)) {
        status.code = InvalidSchemaId;
        return status;
      }

      void *schema_ptr = pv_at(mcap_writer->schemas_, schemaIndex);
      Schema *shcema = (Schema *)schema_ptr;

      // Write the Schema record
      mcap_writer->uncompressedSize_ += ZStdWriter_WriteSchema(output, shcema);
      McapWriter_WrittenSchemaAddNewOne(mcap_writer, channel->schemaId);
      // printf("McapWriter_WriteMessage add schemaId:%d to writtenSchemas_ \n",
      //        channel->schemaId);

      // Update schema statistics
      mcap_writer->statistics_->schemaCount += 1;
    }

    // Write the Channel record
    mcap_writer->uncompressedSize_ += ZStdWriter_WriteChannel(output, channel);

    // Update channel statistics
    int code = Statistics_InitMessageCount(mcap_writer->statistics_,
                                           message->channelId);
    if (code != 0) {
      status.code = Other;
      return status;
    }
    mcap_writer->statistics_->channelCount += 1;
    printf("Statistics_InitMessageCount, channel id:%d \n", message->channelId);
  }

  // Before writing a message that would overflow the current chunk, close it.
  ZStdWriter *chunkWriter = McapWriter_getChunkWriter(mcap_writer);
  if (chunkWriter != NULL && /* Chunked? */
      mcap_writer->uncompressedSize_ !=
          0 && /* Current chunk is not empty/new? */
      9 + McapWriter_getRecordSize(message) +
              mcap_writer->uncompressedSize_ >=
          mcap_writer->chunkSize_ /* Overflowing? */) {

    FileWriter *fileOutput = mcap_writer->output_;
    McapWriter_WriteChunkData(mcap_writer, fileOutput, chunkWriter);
    printf(
        "McapWriter_WriteMessage chunk overflow,  McapWriter_WriteChunkData\n");
  }

  // For the chunk-local message index.
  const uint64_t messageOffset = mcap_writer->uncompressedSize_;

  // Write the message
  mcap_writer->uncompressedSize_ += ZStdWriter_WriteMessage(output, message);

  // printf("check mcap_writer->statistics_->channelMessageCounts: \n");
  ChannelCounterEntry *channel_message_entry, *tmp;
  HASH_ITER(hh, mcap_writer->statistics_->channelMessageCounts,
            channel_message_entry, tmp) {
    if (!channel_message_entry) {
      continue;
    }
    // printf("channel id:%d, count:%ld \n", channel_message_entry->channelId,
    //        channel_message_entry->messageCount);
  }

  // Update message statistics
  bool noSummary = false;
  if (!noSummary) {
    if (mcap_writer->statistics_->messageCount == 0) {
      mcap_writer->statistics_->messageStartTime = message->logTime;
      mcap_writer->statistics_->messageEndTime = message->logTime;
    } else {
      mcap_writer->statistics_->messageStartTime =
          min(mcap_writer->statistics_->messageStartTime, message->logTime);
      mcap_writer->statistics_->messageEndTime =
          max(mcap_writer->statistics_->messageEndTime, message->logTime);
    }

    // mcap_writer->statistics_->messageCount+=1;
    int code = Statistics_IncrementMessageCount(mcap_writer->statistics_,
                                                message->channelId);
    if (code != 0) {
      status.code = Other;
      return status;
    }
  }
  bool noMessageIndex = false;
  if (chunkWriter) {
    if (!noMessageIndex) {

      // Update the message index
      McapWriter_AddMessageIndex(mcap_writer, message->channelId,
                                 message->logTime, messageOffset);
    }

    // Update the chunk index start/end times
    mcap_writer->currentChunkStart_ =
        min(mcap_writer->currentChunkStart_, message->logTime);
    mcap_writer->currentChunkEnd_ =
        max(mcap_writer->currentChunkEnd_, message->logTime);

    // Check if the current chunk is ready to close
    if (mcap_writer->uncompressedSize_ >= mcap_writer->chunkSize_) {
      FileWriter *fileOutput = mcap_writer->output_;
      McapWriter_WriteChunkData(mcap_writer, fileOutput, chunkWriter);
    }
  }

  status.code = Success;
  return status;
}
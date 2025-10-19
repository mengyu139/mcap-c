#include <stdint.h>
#include <stdio.h>
#include <unistd.h>

#include "byte_vector.h"
#include "collector.h"
#include "status.h"

void *_consumer(void *params) {
  RingCollector *collector = (RingCollector *)params;

  uint8_t *read_buffer = collector->writer_buffer;
  uint16_t channel_id;
  uint32_t sequence;
  uint64_t log_time;
  uint64_t pub_time;
  uint64_t data_size;

  Message *message = Message_Create();
  uint64_t read_cnt = 0;

  for (;;) {
    RingBufferEntry *entry, *tmp;
    int count = 0;
    HASH_ITER(hh, collector->mqs->ring_buffers, entry, tmp) {
      if (!RingBuffer_Empty(entry->rb)) {
        count += 1;
        int size = RingBuffer_Read(entry->rb, read_buffer);
        // printf("from ring buffer %d, read size: %d\n", entry->channel_id, size);

        data_size = RingBuffer_ParseDataSize(read_buffer);
        channel_id = RingBuffer_ParseChannelId(read_buffer);
        sequence = RingBuffer_ParseSequence(read_buffer);
        log_time = RingBuffer_ParseLogTime(read_buffer);
        pub_time = RingBuffer_ParsePublishTime(read_buffer);

        // printf(
        //     "from ring buffer %d, read size: %d, data_size:%lu, channel_id:%d, "
        //     "seq:%d, logtime:%lu ns, "
        //     "pubtime:%lu ns\n",
        //     entry->channel_id, size, data_size, channel_id, sequence, log_time,
        //     pub_time);

        read_cnt += 1;

        message->channelId = channel_id;
        message->publishTime = pub_time;
        message->logTime = log_time;
        message->dataSize = data_size;
        message->sequence = sequence;
        message->data = read_buffer + RingBuffer_ExtraSize();

        Status status =
            McapWriter_WriteMessage(collector->mcap_writer, message);
        if (!Status_ok(status)) {
          printf("ERROR! McapWriter_WriteMessage failed, code:%d, channel:%d, "
                 "sequence:%d\n",
                 status.code, message->channelId, message->sequence);
        }
      }
    }

    usleep(100);

    int v = atomic_load(&collector->global_close);
    if (v && count == 0) {
      printf("Exit consumer ... read_cnt:%ld \n", read_cnt);
      break;
    }
  }

  Message_Destroy(message);

  return NULL;
}

int RingCollector_launch_consumer(RingCollector *collector) {
  int code = pthread_create(&collector->p_consumer_thread, NULL, _consumer,
                 (void *)(collector));
  return code;
}
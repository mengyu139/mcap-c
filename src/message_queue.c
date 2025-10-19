#include "message_queue.h"
#include <stdio.h>
#include <time.h>

MessageQueues *MessageQueues_Create() {
  MessageQueues *mq = malloc(sizeof(MessageQueues));
  if (!mq) {
    return NULL;
  }

  mq->ring_buffers = NULL;

  return mq;
}

void MessageQueues_Destroy(MessageQueues *mqs) {
  if (!mqs) {
    return;
  }
  RingBufferEntry *entry, *tmp;
  HASH_ITER(hh, mqs->ring_buffers, entry, tmp) {
    HASH_DEL(mqs->ring_buffers, entry);
    RingBuffer_Destroy(entry->rb);
    free(entry);
  }
  mqs->ring_buffers = NULL;

  free(mqs);
}

int MessageQueues_AddRingBuffer(MessageQueues *mqs, uint16_t channel_id,
                                uint64_t size) {
  if (!mqs) {
    return -1;
  }

  RingBufferEntry *entry = NULL;
  HASH_FIND(hh, mqs->ring_buffers, &channel_id, sizeof(ChannelId), entry);
  if (entry) {
    printf("ERROR! MessageQueues_AddRingBuffer failed, channel id: %d already "
           "exists\n",
           channel_id);
    return -1;
  }

  RingBufferEntry *rb_entry =
      (RingBufferEntry *)malloc(sizeof(RingBufferEntry));
  rb_entry->channel_id = channel_id;
  rb_entry->rb = RingBuffer_Create(size);

  HASH_ADD(hh, mqs->ring_buffers, channel_id, sizeof(ChannelId), rb_entry);
  return 0;
}

RingBuffer *MessageQueues_GetRingBuffer(MessageQueues *mqs,
                                        uint16_t channel_id) {
  if (!mqs) {
    return NULL;
  }

  RingBufferEntry *entry = NULL;
  HASH_FIND(hh, mqs->ring_buffers, &channel_id, sizeof(ChannelId), entry);
  if (!entry) {
    return NULL;
  }

  return entry->rb;
}
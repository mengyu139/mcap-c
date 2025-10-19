#ifndef MESSAGE_QUEUE_H
#define MESSAGE_QUEUE_H

#include "ring_buffer.h"
#include "utstring.h"
#include "uthash.h"
#include "types.h"

typedef struct {
    ChannelId channel_id; // 键
    RingBuffer* rb;   // 值
    UT_hash_handle hh;   // uthash 必需字段
  } RingBufferEntry;


typedef struct {
    RingBufferEntry *ring_buffers;

} MessageQueues;


MessageQueues* MessageQueues_Create();

void MessageQueues_Destroy(MessageQueues* mqs);

int MessageQueues_AddRingBuffer(MessageQueues* mqs, uint16_t channel_id, uint64_t size);

RingBuffer* MessageQueues_GetRingBuffer(MessageQueues* mqs, uint16_t channel_id);

#endif
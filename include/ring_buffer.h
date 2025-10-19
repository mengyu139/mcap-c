#ifndef RING_BUFFER_H
#define RING_BUFFER_H

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <pthread.h>
#include <stdatomic.h>

#include "byte_vector.h"
#include "point_vector.h"
#include "uthash.h"
#include "utstring.h"
#include "point_vector.h"


typedef struct {
    uint8_t* data;
    uint64_t read_pos;
    uint64_t write_pos;
    uint64_t count;
    uint64_t size;
    atomic_int message_count;
    pthread_mutex_t lock;
} RingBuffer;


RingBuffer* RingBuffer_Create(uint64_t size);

void RingBuffer_Destroy(RingBuffer* rb);

bool RingBuffer_Write(RingBuffer* rb, uint8_t* data, uint64_t size, uint16_t channel_id, uint32_t sequence, uint64_t logTime, uint64_t publishTime);

uint8_t* RingBuffer_Require(RingBuffer *rb, uint64_t size);

uint64_t RingBuffer_Read(RingBuffer *rb, uint8_t* dst);

bool RingBuffer_Empty(RingBuffer *rb);

uint16_t RingBuffer_ExtraSize();


uint64_t RingBuffer_ParseDataSize(uint8_t* buffer);
uint16_t RingBuffer_ParseChannelId(uint8_t* buffer);
uint32_t RingBuffer_ParseSequence(uint8_t* buffer);
uint64_t RingBuffer_ParseLogTime(uint8_t* buffer);
uint64_t RingBuffer_ParsePublishTime(uint8_t* buffer);


#endif
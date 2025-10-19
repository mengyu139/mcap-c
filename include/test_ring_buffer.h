#ifndef TEST_RING_BUFFER_H
#define TEST_RING_BUFFER_H

#include "message_queue.h"
#include "mcap_writer.h"

typedef struct {
  MessageQueues *mqs;
  int mqs_index;
  int sleep_ms;
  int write_size;
} ProducerParams;

typedef struct {
  MessageQueues *mqs;
  McapWriter* writer;
} ConsumerParams;

void *producer(void *p_params);
void *consumer(void *c_params);

void test_ring_buffer_producer_consumer();

#endif
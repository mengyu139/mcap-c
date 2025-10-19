#include "test_ring_buffer.h"
#include "mcap_writer.h"
#include "message_queue.h"
#include "ring_buffer.h"
#include "status.h"
#include <unistd.h>

atomic_int global_close;

int run_time_second = 3;

void *producer(void *p_params) {
  ProducerParams *params = (ProducerParams *)p_params;
  uint8_t *buffer = malloc(10000);

  RingBufferEntry *entry;
  HASH_FIND(hh, params->mqs->ring_buffers, &(params->mqs_index), sizeof(ChannelId), entry);

  if (!entry) {
    printf("ERROR! producer not found ring buffer for channel:%d\n",
           params->mqs_index);
    return NULL;
  }

  RingBuffer *rb = entry->rb;

  sleep(1);

  int write_success_cnt = 0;
  int write_failed_cnt = 0;

  for (uint64_t i = 0; i < (uint64_t)(1000 / params->sleep_ms) * run_time_second; i++) {
    uint64_t tick = (i + 1) * params->sleep_ms * 1000000; // ns
    bool ok = RingBuffer_Write(rb, buffer, params->write_size,
                               params->mqs_index, i, tick, tick);
    if (!ok) {
      write_failed_cnt += 1;

      printf("----->producer:%d, write failed\n", params->mqs_index);
    } else {
      write_success_cnt += 1;
      printf("----->producer:%d, write successs, size: %d\n", params->mqs_index,
             params->write_size);
    }
    // sleep(1);
    usleep(1000 * params->sleep_ms);
  }

  free(buffer);

  printf("exit producer ... write_success_cnt:%d, write_failed_cnt:%d \n",
         write_success_cnt, write_failed_cnt);

  if (params->mqs_index == 1) {
    sleep(3);
    atomic_store(&global_close, 1);
    printf("sent close signal ... \n");
  }

  return NULL;
}

void *consumer(void *c_params) {
  ConsumerParams *params = (ConsumerParams *)c_params;
  uint8_t *read_buffer = malloc(10000);

  uint16_t channel_id;
  uint32_t sequence;
  uint64_t log_time;
  uint64_t pub_time;
  uint64_t data_size;

  int read_cnt = 0;

  Message *message = Message_Create();

  for (;;) {
    RingBufferEntry *entry, *tmp;
    int count = 0;
    HASH_ITER(hh, params->mqs->ring_buffers, entry, tmp) {
      if (!RingBuffer_Empty(entry->rb)) {
        count += 1;
        int size = RingBuffer_Read(entry->rb, read_buffer);
        printf("from ring buffer %d, read size: %d\n", entry->channel_id, size);

        data_size = RingBuffer_ParseDataSize(read_buffer);
        channel_id = RingBuffer_ParseChannelId(read_buffer);
        sequence = RingBuffer_ParseSequence(read_buffer);
        log_time = RingBuffer_ParseLogTime(read_buffer);
        pub_time = RingBuffer_ParsePublishTime(read_buffer);

        printf("from ring buffer %d, read size: %d, data_size:%lu, channel_id:%d, "
               "seq:%d, logtime:%lu, "
               "pubtime:%lu \n",
               entry->channel_id, size, data_size, channel_id, sequence,
               log_time/1000, pub_time/1000);

        read_cnt += 1;

        message->channelId = channel_id;
        message->publishTime = pub_time;
        message->logTime = log_time;
        message->dataSize = data_size;
        message->sequence = sequence;
        message->data = read_buffer + RingBuffer_ExtraSize();

        McapWriter_WriteMessage(params->writer, message);
      }
    }

    usleep(100);

    int v = atomic_load(&global_close);
    if (v && count == 0) {
      printf("exit consumer ... read_cnt:%d \n", read_cnt);
      break;
    }
  }

  free(read_buffer);
  Message_Destroy(message);
  return NULL;
}

void test_ring_buffer_producer_consumer() {
  atomic_store(&global_close, 0);

  pthread_t p_t1, p_t2, c_t1;

  MessageQueues *mqs = MessageQueues_Create();
  MessageQueues_AddRingBuffer(mqs, 1, 1024 * 3);
  MessageQueues_AddRingBuffer(mqs, 2, 1024 * 3);
  MessageQueues_AddRingBuffer(mqs, 3, 1024 * 3);

  ProducerParams p1_params, p2_params;
  ConsumerParams c1_params;

  McapWriter *writer = McapWriter_Create();

  Schema *schema = Schema_Create();
  Schema_SetEncoding(schema, "proto");
  Schema_SetName(schema, "test");
  Schema_SetData(schema, "example");

  McapWriter_AddSchema(writer, schema);

  Channel *channel1 = Channel_Create("/test1", "protobuf", schema->id);
  McapWriter_AddChannel(writer, channel1);
  printf("write add channel1, id: %d \n", channel1->id);

  Channel *channel2 = Channel_Create("/test2", "protobuf", schema->id);
  McapWriter_AddChannel(writer, channel2);
  printf("write add channel2, id: %d \n", channel2->id);

  p1_params.mqs = mqs;
  p1_params.mqs_index = channel1->id;
  p1_params.sleep_ms = 100;
  p1_params.write_size = 100;

  p2_params.mqs = mqs;
  p2_params.mqs_index = channel2->id;
  p2_params.sleep_ms = 20;
  p2_params.write_size = 1000;

  Status status = McapWriter_Open(writer, "test1.mcap", 1024 * 1024);
  if (!Status_ok(status)) {
    printf("ERROR mcap writer open failed!\n");
    return;
  }
  c1_params.mqs = mqs;
  c1_params.writer = writer;

  pthread_create(&p_t1, NULL, producer, (void *)(&p1_params));
  pthread_create(&p_t2, NULL, producer, (void *)(&p2_params));
  pthread_create(&c_t1, NULL, consumer, (void *)(&c1_params));

  pthread_join(p_t1, NULL);
  pthread_join(p_t2, NULL);
  pthread_join(c_t1, NULL);

  MessageQueues_Destroy(mqs);

  McapWriter_Close(writer);
  McapWriter_Destroy(writer);
}
#include "ring_buffer.h"

RingBuffer *RingBuffer_Create(uint64_t size) {
  RingBuffer *rb = malloc(sizeof(RingBuffer));
  if (!rb) {
    return NULL;
  }
  rb->data = malloc(size);
  if (rb->data == NULL) {
    return NULL;
  }
  memset(rb->data, 0, size);

  rb->size = size;
  rb->read_pos = 0;
  rb->write_pos = 0;
  rb->count = 0;

  atomic_store(&(rb->message_count), 0);

  return rb;
}

void RingBuffer_Destroy(RingBuffer *rb) {
  if (!rb) {
    return;
  }
  if (rb->data) {
    free(rb->data);
    rb->data = NULL;
  }
  free(rb);
}

uint16_t RingBuffer_ExtraSize() {
  // memcpy(dst, (&size), 8);             // data size
  // memcpy(dst + 8, (&channel_id), 2);   // channel_id
  // memcpy(dst + 10, (&sequence), 4);    // sequence
  // memcpy(dst + 14, (&logTime), 8);     // logTime
  // memcpy(dst + 22, (&publishTime), 8); // publishTime
  return 30;
}

uint8_t *RingBuffer_Require(RingBuffer *rb, uint64_t size) {
  if (!rb || size == 0) {
    printf("ERROR, empty point or size = 0 \n");
    return NULL;
  }

  // we need add length
  size += RingBuffer_ExtraSize();
  if (size > rb->size) {
    printf("ERROR RingBuffer_Require, write size:%ld, "
           "buffer size:%ld, oversize! \n",
           size, rb->size);
    return NULL;
  }

  pthread_mutex_lock(&(rb->lock));

  if (rb->write_pos + size > rb->size) {
    rb->write_pos = 0;
    if (rb->read_pos == 0) {
      printf("ERROR RingBuffer_Require, current write pos:%ld, write size:%ld, "
             "buffer size:%ld, write full and overlap! \n",
             rb->write_pos, size, rb->size);
      pthread_mutex_unlock(&(rb->lock));
      return NULL;
    }
  }

  if (rb->write_pos + size > rb->size) {
    printf("ERROR RingBuffer_Require, current write pos:%ld, write size:%ld, "
           "buffer size:%ld, overflow! \n",
           rb->write_pos, size, rb->size);
    pthread_mutex_unlock(&(rb->lock));
    return NULL;
  }

  if (rb->write_pos < rb->read_pos) {
    if (rb->write_pos + size > rb->read_pos) {
      printf("ERROR RingBuffer_Require, current write pos:%ld, write size:%ld, "
             "read_pos size:%ld, overlap! \n",
             rb->write_pos, size, rb->read_pos);
      pthread_mutex_unlock(&(rb->lock));
      return NULL;
    }
  }

  uint8_t *ptr = rb->data + rb->write_pos;
  rb->write_pos += size;
  rb->count += size;
  //   printf("RingBuffer_Require, new write pos:%d, count:%d\n", rb->write_pos,
  //          rb->count);

  pthread_mutex_unlock(&(rb->lock));
  return ptr;
}

bool RingBuffer_Write(RingBuffer *rb, uint8_t *data, uint64_t size,
                      uint16_t channel_id, uint32_t sequence, uint64_t logTime,
                      uint64_t publishTime) {
  uint8_t *dst = RingBuffer_Require(rb, size);
  if (!dst) {
    return false;
  }

  memcpy(dst, (&size), 8);             // data size
  memcpy(dst + 8, (&channel_id), 2);   // channel_id
  memcpy(dst + 10, (&sequence), 4);    // sequence
  memcpy(dst + 14, (&logTime), 8);     // logTime
  memcpy(dst + 22, (&publishTime), 8); // publishTime
  memcpy(dst + 30, data, size);
  atomic_fetch_add(&(rb->message_count), 1);
  return true;
}

uint64_t RingBuffer_Read(RingBuffer *rb, uint8_t *dst) {
  if (!rb) {
    printf("RingBuffer_Read, empty rb!\n");
    return 0;
  }

  pthread_mutex_lock(&(rb->lock));
  if (rb->count == 0) {
    pthread_mutex_unlock(&(rb->lock));
    return 0;
  }

  //   printf("RingBuffer_Read read_pos:%d\n", rb->read_pos);

  uint8_t *ptr = rb->data + rb->read_pos;
  uint64_t data_size;
  // uint16_t channel_id;
  // uint32_t sequence;
  // uint64_t log_time;
  // uint64_t pub_time;

  // memcpy(&data_size, ptr, 8);
  data_size = RingBuffer_ParseDataSize(ptr);
  if (data_size == 0 && rb->count > 0) {
    rb->read_pos = 0;

    ptr = rb->data + rb->read_pos;
    // memcpy(&data_size, ptr, 8);
    data_size = RingBuffer_ParseDataSize(ptr);
  }

  // channel_id = RingBuffer_ParseChannelId(ptr);
  // sequence = RingBuffer_ParseSequence(ptr);
  // log_time = RingBuffer_ParseLogTime(ptr);
  // pub_time = RingBuffer_ParsePublishTime(ptr);

  memcpy(dst, ptr, data_size + RingBuffer_ExtraSize());

  // clear
  memset(ptr, 0, data_size + RingBuffer_ExtraSize());

  int size = data_size + RingBuffer_ExtraSize();
  rb->count -= size;
  rb->read_pos += size;
  if (rb->read_pos >= rb->size) {
    rb->read_pos = 0;
  }

  pthread_mutex_unlock(&(rb->lock));

  atomic_fetch_sub(&(rb->message_count), 1);

  return data_size + RingBuffer_ExtraSize();
}

bool RingBuffer_Empty(RingBuffer *rb) {
  int v = atomic_load(&(rb->message_count));
  return v == 0;
}

uint64_t RingBuffer_ParseDataSize(uint8_t *buffer) {
  uint64_t data_size;
  memcpy(&data_size, buffer, 8);
  return data_size;
}

uint16_t RingBuffer_ParseChannelId(uint8_t *buffer) {
  uint16_t channel_id;
  memcpy(&channel_id, buffer + 8, 2);
  return channel_id;
}

uint32_t RingBuffer_ParseSequence(uint8_t *buffer) {
  uint32_t sequence;
  memcpy(&sequence, buffer + 10, 4);
  return sequence;
}
uint64_t RingBuffer_ParseLogTime(uint8_t *buffer) {
  uint64_t log_time;
  memcpy(&log_time, buffer + 14, 8);
  return log_time;
}

uint64_t RingBuffer_ParsePublishTime(uint8_t *buffer) {
  uint64_t pub_time;
  memcpy(&pub_time, buffer + 22, 8);
  return pub_time;
}

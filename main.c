#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "CompressedImage.pb-c.h"
#include "Point2.pb-c.h"
#include "file_writer.h"
#include "mcap_writer.h"
#include "message_queue.h"
#include "ring_buffer.h"
#include "status.h"
#include "test_collector.h"
#include "test_ring_buffer.h"
#include "types.h"
#include "zstd.h"

int test_point_pb() {
  Foxglove__Point2 point2 = FOXGLOVE__POINT2__INIT;
  point2.x = 1;
  point2.y = 2;

  size_t len = foxglove__point2__get_packed_size(&point2);
  uint8_t *buf = malloc(len);

  foxglove__point2__pack(&point2, buf);

  printf("Serialized data length: %zu\n", len);

  Foxglove__Point2 *unpacked = foxglove__point2__unpack(NULL, len, buf);
  if (!unpacked) {
    fprintf(stderr, "Failed to unpack message\n");
    free(buf);
    return 1;
  }

  printf("Unpacked: x=%f, y=%f\n", unpacked->x, unpacked->y);

  // 3. 清理
  foxglove__point2__free_unpacked(unpacked, NULL);
  free(buf);
  return 0;
}

int test_image_pb() {
  Foxglove__CompressedImage image = FOXGLOVE__COMPRESSED_IMAGE__INIT;
  Arnold__Common__Proto__Header header = ARNOLD__COMMON__PROTO__HEADER__INIT;

  header.sequence_num = 123;

  uint8_t *data = malloc(10000);

  image.header = &header;
  image.data.data = data;
  image.data.len = 1000;
  image.format = "h264";

  size_t len = foxglove__compressed_image__get_packed_size(&image);
  uint8_t *buf = malloc(100000);

  int code = foxglove__compressed_image__pack(&image, buf);
  if (code != 0) {
    printf("foxglove__compressed_image__pack failed, code: %d\n", code);
    free(buf);
    free(data);
    return -1;
  }

  printf("Serialized data length: %zu\n", len);

  Foxglove__CompressedImage *unpacked =
      foxglove__compressed_image__unpack(NULL, len, buf);
  if (!unpacked) {
    fprintf(stderr, "Failed to unpack message\n");
    free(buf);
    free(data);
    // free(header);
    return 1;
  }

  printf("Unpacked: seq=%d, data len: %d\n", unpacked->header->sequence_num,
         (int)(unpacked->data.len));

  // 3. 清理
  foxglove__compressed_image__free_unpacked(unpacked, NULL);
  free(buf);
  free(data);
  // free(header);
  return 0;
}

int test_image_pb_2() {
  uint8_t *data = malloc(10000);
  uint8_t *buffer = malloc(10000);

  Foxglove__CompressedImage img_pb = FOXGLOVE__COMPRESSED_IMAGE__INIT;
  Arnold__Common__Proto__Header header = ARNOLD__COMMON__PROTO__HEADER__INIT;
  // Arnold__Common__Proto__Header *header =
  // malloc(sizeof(Arnold__Common__Proto__Header));
  // arnold__common__proto__header__init(header);

  header.timestamp = 1;
  header.sequence_num = 1;
  header.module_name = "camera";

  img_pb.header = &header;
  img_pb.data.data = data;
  img_pb.data.len = 1000;
  img_pb.format = "h264";
  // img_pb.frame_id = "camera_optical_frame";

  size_t len = foxglove__compressed_image__get_packed_size(&img_pb);
  printf("foxglove__compressed_image__get_packed_size: %ld \n", len);

  int code = foxglove__compressed_image__pack(&img_pb, buffer);
  if (code != 0) {
    printf("ERROR! foxglove__compressed_image__pack failed code: %d\n", code);
    free(data);
    free(buffer);
    // free(header);
    return -1;
  }

  free(data);
  free(buffer);
  // free(header);

  return 0;
}

void test_statistics() {
  Statistics *statistics = Statistics_Create();

  Statistics_IncrementMessageCount(statistics, 1);
  Statistics_IncrementMessageCount(statistics, 1);

  Statistics_IncrementMessageCount(statistics, 2);
  Statistics_IncrementMessageCount(statistics, 2);
  Statistics_IncrementMessageCount(statistics, 2);

  Statistics_InitMessageCount(statistics, 3);

  Statistics_PrintChannelCounts(statistics);

  Statistics_Destroy(statistics);
}

void test_channel() {
  Channel *channel = Channel_Create("imu", "protobuf", 1);
  Channel_Print(channel, true);
  Channel_Destroy(channel);
}

void test_chunk_index() {
  ChunkIndex *chunk_index = ChunkIndex_Create();

  ChunkIndex_AddOffset(chunk_index, 1, 2);
  ChunkIndex_AddOffset(chunk_index, 1, 3);

  int offset = ChunkIndex_GetOffset(chunk_index, 1);
  printf("channel: %d, offset: %d \n", 1, offset);

  ChunkIndex_AddOffset(chunk_index, 2, 300);
  offset = ChunkIndex_GetOffset(chunk_index, 2);
  printf("channel: %d, offset: %d \n", 2, offset);

  ChunkIndex_Destroy(chunk_index);
}

void test_file_writer() {
  FileWriter *file_writer = FileWriter_Create();
  file_writer->crcEnabled = true;

  printf("before write, crc:%x \n", file_writer->crc_);

  FileWriter_Open(file_writer, "./test_file.txt");

  FileWriter_Write(file_writer, (uint8_t *)"abcd", 4);

  FileWriter_Flush(file_writer);
  FileWriter_End(file_writer);

  printf("after write, crc:%x \n", file_writer->crc_);

  FileWriter_Destroy(file_writer);
}

void test_mcap_writer() {
  McapWriter *mcap_writer = McapWriter_Create();
  if (!mcap_writer) {
    printf("ERROR create mcap writer failed\n");
    return;
  }

  Status status = McapWriter_Open(mcap_writer, "test.mcap", 1024 * 768);
  if (!Status_ok(status)) {
    printf("mcap open failed, status: %d \n", status.code);
    McapWriter_Destroy(mcap_writer);
    return;
  }

  Schema *schema = Schema_Create();
  if (!schema) {
    printf("ERROR create schema failed\n");
    McapWriter_Destroy(mcap_writer);
    return;
  }
  Schema_SetEncoding(schema, "proto");
  Schema_SetName(schema, "test");
  Schema_SetData(schema, "example");

  McapWriter_AddSchema(mcap_writer, schema);

  Channel *channel = Channel_Create("topic", "protobuf", schema->id);
  if (!channel) {
    printf("ERROR create channel failed\n");
    McapWriter_Destroy(mcap_writer);
    Schema_Destroy(schema);
    return;
  }
  McapWriter_AddChannel(mcap_writer, channel);

  printf("write add channel, id: %d \n", channel->id);

  Message *message = Message_Create();
  if (!message) {
    printf("ERROR create message failed\n");
    Schema_Destroy(schema);
    Channel_Destroy(channel);
    McapWriter_Destroy(mcap_writer);
    return;
  }

  int size = 1024 * 1024;
  uint8_t *buffer = (uint8_t *)malloc(size);

  for (int i = 0; i < size; i++) {
    buffer[i] = i % 255;
  }

  message->data = buffer;
  message->channelId = channel->id;
  message->dataSize = size;
  message->logTime = 100;
  message->publishTime = 100;
  message->sequence = 0;

  status = McapWriter_WriteMessage(mcap_writer, message);
  if (!Status_ok(status)) {
    printf("ERROR, McapWriter_WriteMessage failed, code: %d\n", status.code);
    Schema_Destroy(schema);
    Channel_Destroy(channel);
    McapWriter_Destroy(mcap_writer);
    Message_Destroy(message);
    return;
  }

  message->sequence = 1;
  status = McapWriter_WriteMessage(mcap_writer, message);
  if (!Status_ok(status)) {
    printf("ERROR, McapWriter_WriteMessage failed, code: %d\n", status.code);
    Schema_Destroy(schema);
    Channel_Destroy(channel);
    McapWriter_Destroy(mcap_writer);
    Message_Destroy(message);
    return;
  }

  McapWriter_Close(mcap_writer);
  Schema_Destroy(schema);
  Channel_Destroy(channel);
  McapWriter_Destroy(mcap_writer);
  Message_Destroy(message);
  free(buffer);
}

void test_utstring() {
  UT_string *str = NULL;
  utstring_new(str);
  utstring_printf(str, "Hello");

  // 获取char*指针（指向内部缓冲区）
  const char *c_str = utstring_body(str);
  printf("C string: %s, len: %ld \n", c_str,
         utstring_len(str)); // 输出: Hello, 世界

  utstring_free(str);
}

void test_chunk() {
  Chunk *chunk = Chunk_Create();
  Chunk_SetCompression(chunk, "zstd");
  Chunk_Destroy(chunk);
}

void test_message() {
  Message *message = Message_Create();

  Message_Destroy(message);
}

void test_message_index() {
  MessageIndex *message = MessageIndex_Create(0);
  MessageIndex_AddRecord(message, 1000, 2000);
  MessageIndex_Destroy(message);
}

void test_char_array() { printf("array size: %ld \n", sizeof(Profile)); }

void test_zstd_writer() {
  ZStdWriter *zstd_writer = ZStdWriter_Create(1024 * 1024, true);

  ZStdWriter_Destroy(zstd_writer);
}

void test_byte_vector() {
  ByteVector *byte_vector = ByteVector_Create(10);
  if (!byte_vector) {
    printf("create byte vector failed \n");
    return;
  }
  ByteVector_Insert(byte_vector, (const uint8_t *)"hello", 5);
  ByteVector_Insert(byte_vector, (const uint8_t *)"hello", 5);
  ByteVector_Insert(byte_vector, (const uint8_t *)"hello", 5);
  ByteVector_Insert(byte_vector, (const uint8_t *)"hello", 5);

  printf("bytevector size: %ld, capacity: %ld \n", byte_vector->size,
         byte_vector->capacity);
  ByteVector_Print(byte_vector);

  ByteVector_Resize(byte_vector, 1000, 0);
  printf("after resize\n");
  printf("bytevector size: %ld, capacity: %ld \n", byte_vector->size,
         byte_vector->capacity);
  ByteVector_Print(byte_vector);

  ByteVector_Destroy(byte_vector);
}

void *write_to_rb(void *rb_ptr) {
  RingBuffer *rb = (RingBuffer *)rb_ptr;
  uint8_t *buffer = malloc(10000);

  for (int i = 0; i < 5; i++) {
    RingBuffer_Write(rb, buffer, 200, 1, i, i, i);
    sleep(1);
  }

  free(buffer);
  return NULL;
}

void *read_from_rb(void *rb_ptr) {
  RingBuffer *rb = (RingBuffer *)rb_ptr;

  uint8_t *read_buffer = malloc(10000);

  for (int i = 0; i < 10; i++) {
    int size = RingBuffer_Read(rb, read_buffer);
    printf("read size: %d\n", size);
    sleep(1);
  }

  free(read_buffer);
  return NULL;
}

void test_ring_buffer() {
  RingBuffer *rb = RingBuffer_Create(5000);

  uint8_t *buffer = malloc(10000);
  uint8_t *read_buffer = malloc(10000);
  uint16_t channel_id;
  uint32_t sequence;
  uint64_t log_time;
  uint64_t pub_time;
  uint64_t data_size;

  RingBuffer_Write(rb, buffer, 100, 1, 1, 1, 1);
  RingBuffer_Write(rb, buffer, 500, 1, 2, 2, 2);

  uint64_t size = RingBuffer_Read(rb, read_buffer);
  data_size = RingBuffer_ParseChannelId(read_buffer);
  channel_id = RingBuffer_ParseChannelId(read_buffer);
  sequence = RingBuffer_ParseSequence(read_buffer);
  log_time = RingBuffer_ParseLogTime(read_buffer);
  pub_time = RingBuffer_ParsePublishTime(read_buffer);

  printf("read size: %ld,data_size:%ld,channel_id:%d, seq:%d, logtime:%ld, "
         "pubtime:%ld  "
         "compare: %d \n",
         size, data_size, channel_id, sequence, log_time, pub_time,
         memcmp(buffer, read_buffer + 30, data_size));

  size = RingBuffer_Read(rb, read_buffer);
  data_size = RingBuffer_ParseChannelId(read_buffer);
  channel_id = RingBuffer_ParseChannelId(read_buffer);
  sequence = RingBuffer_ParseSequence(read_buffer);
  log_time = RingBuffer_ParseLogTime(read_buffer);
  pub_time = RingBuffer_ParsePublishTime(read_buffer);

  printf("read size: %ld,data_size:%ld,channel_id:%d, seq:%d, logtime:%ld, "
         "pubtime:%ld  "
         "compare: %d \n",
         size, data_size, channel_id, sequence, log_time, pub_time,
         memcmp(buffer, read_buffer + 30, data_size));

  RingBuffer_Write(rb, buffer, 200, 1, 3, 3, 3);

  size = RingBuffer_Read(rb, read_buffer);
  data_size = RingBuffer_ParseChannelId(read_buffer);
  channel_id = RingBuffer_ParseChannelId(read_buffer);
  sequence = RingBuffer_ParseSequence(read_buffer);
  log_time = RingBuffer_ParseLogTime(read_buffer);
  pub_time = RingBuffer_ParsePublishTime(read_buffer);

  printf("read size: %ld,data_size:%ld,channel_id:%d, seq:%d, logtime:%ld, "
         "pubtime:%ld  "
         "compare: %d \n",
         size, data_size, channel_id, sequence, log_time, pub_time,
         memcmp(buffer, read_buffer + 30, data_size));

  RingBuffer_Write(rb, buffer, 200, 1, 4, 4, 4);
  size = RingBuffer_Read(rb, read_buffer);
  data_size = RingBuffer_ParseChannelId(read_buffer);
  channel_id = RingBuffer_ParseChannelId(read_buffer);
  sequence = RingBuffer_ParseSequence(read_buffer);
  log_time = RingBuffer_ParseLogTime(read_buffer);
  pub_time = RingBuffer_ParsePublishTime(read_buffer);

  printf("read size: %ld,data_size:%ld,channel_id:%d, seq:%d, logtime:%ld, "
         "pubtime:%ld  "
         "compare: %d \n",
         size, data_size, channel_id, sequence, log_time, pub_time,
         memcmp(buffer, read_buffer + 30, data_size));

  // pthread_t thread1, thread2;

  // pthread_create(&thread1, NULL, write_to_rb, (void *)rb);
  // pthread_create(&thread2, NULL, read_from_rb, (void *)rb);

  // pthread_join(thread1, NULL);
  // pthread_join(thread2, NULL);

  // for(int i=0; i< 8; i++){
  //   printf("byte: %d \n", rb->data[i]);
  // }
  // printf("\n");

  RingBuffer_Destroy(rb);
  free(buffer);
  free(read_buffer);
}

void test_mq() {
  MessageQueues *mqs = MessageQueues_Create();

  MessageQueues_AddRingBuffer(mqs, 1, 100000);
  MessageQueues_AddRingBuffer(mqs, 2, 100000);

  MessageQueues_Destroy(mqs);
}

int main() {
  // test_ring_buffer();
  // test_image_pb();
  // test_channel();
  // test_statistics();
  // test_chunk();
  // test_chunk_index();
  // test_file_writer();
  // test_byte_vector();
  // test_mcap_writer();
  // test_utstring();
  // test_message();
  // test_message_index();
  // test_char_array();
  // test_zstd_writer();
  // test_byte_vector();

  // test_mq();
  // test_ring_buffer_producer_consumer();
  // test_image_pb();
  // test_image_pb_2();
  test_collector();
  return 0;
}
#include "CompressedImage.pb-c.h"
#include "IMUMeasurement.pb-c.h"
#include "MagneticEncoder.pb-c.h"
#include "TactileMeasurement.pb-c.h"
#include "Vector3.pb-c.h"
#include "collector.h"
#include "message_queue.h"
#include "ring_buffer.h"
#include "types.h"
#include <math.h>
#include <protobuf-c/protobuf-c.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

const char *CameraFormar = "h264";

int RingCollector_add_camera_message(RingCollector *collector,
                                     uint8_t camera_index, uint8_t *data,
                                     uint64_t data_size, uint32_t sequence,
                                     uint64_t logTime, uint64_t publishTime,
                                     ChannelId channel_id) {
  RingBuffer *rb = MessageQueues_GetRingBuffer(collector->mqs, channel_id);

  if (!rb) {
    return -1;
  }

  Foxglove__CompressedImage img_pb = FOXGLOVE__COMPRESSED_IMAGE__INIT;
  Arnold__Common__Proto__Header header = ARNOLD__COMMON__PROTO__HEADER__INIT;

  header.timestamp = publishTime;
  header.sequence_num = sequence;
  header.module_name = "camera";

  img_pb.header = &header;
  img_pb.data.data = data;
  img_pb.data.len = data_size;
  img_pb.format = "h264";

  size_t len = foxglove__compressed_image__get_packed_size(&img_pb);
  // printf("foxglove__compressed_image__get_packed_size: %ld \n", len);

  uint8_t *buffer = NULL;
  if (camera_index == 0) {
    buffer = RingCollector_get_cam0_pb_buffer(collector, len);
  } else if (camera_index == 1) {
    buffer = RingCollector_get_cam1_pb_buffer(collector, len);
  } else if (camera_index == 2) {
    buffer = RingCollector_get_cam2_pb_buffer(collector, len);
  } else {
    printf("ERROR! RingCollector_add_camera_message, wrong camera index"
           "channel_id: %d \n",
           channel_id);
    return -1;
  }

  if (!buffer) {
    printf("ERROR! RingCollector_add_camera_message, malloc buffer failed, "
           "channel_id: %d \n",
           channel_id);
    return -1;
  }

  foxglove__compressed_image__pack(&img_pb, buffer);

  bool ok = RingBuffer_Write(rb, buffer, len, channel_id, sequence, logTime,
                             publishTime);
  if (!ok) {
    return -2;
  }
  return 0;
}

int RingCollector_AddCamera0Message(RingCollector *collector, uint8_t *data,
                                    uint64_t data_size, uint32_t sequence,
                                    uint64_t logTime, uint64_t publishTime) {

  return RingCollector_add_camera_message(collector, 0, data, data_size,
                                          sequence, logTime, publishTime,
                                          collector->camera_channel_id_mid);
}
int RingCollector_AddCamera1Message(RingCollector *collector, uint8_t *data,
                                    uint64_t data_size, uint32_t sequence,
                                    uint64_t logTime, uint64_t publishTime) {

  return RingCollector_add_camera_message(collector, 1, data, data_size,
                                          sequence, logTime, publishTime,
                                          collector->camera_channel_id_left);
}
int RingCollector_AddCamera2Message(RingCollector *collector, uint8_t *data,
                                    uint64_t data_size, uint32_t sequence,
                                    uint64_t logTime, uint64_t publishTime) {

  return RingCollector_add_camera_message(collector, 2, data, data_size,
                                          sequence, logTime, publishTime,
                                          collector->camera_channel_id_right);
}

int RingCollector_AddIMUMessage(RingCollector *collector, int64_t gyro_x,
                                int64_t gyro_y, int64_t gyro_z, int64_t acc_x,
                                int64_t acc_y, int64_t acc_z, uint32_t sequence,
                                uint64_t logTime, uint64_t publishTime) {

  RingBuffer *rb =
      MessageQueues_GetRingBuffer(collector->mqs, collector->imu_channe_id);

  if (!rb) {
    return -1;
  }

  Arnold__Common__Proto__Header *header = &collector->imu_header_pb;
  Foxglove__IMUMeasurement *imu_pb = &collector->imu_pb;

  foxglove__imumeasurement__init(imu_pb);
  arnold__common__proto__header__init(header);
  foxglove__vector3__init(&collector->imu_acc_vec3_pb);
  foxglove__vector3__init(&collector->imu_gyro_vec3_pb);

  header->timestamp = publishTime;
  header->sequence_num = sequence;
  imu_pb->header = header;

  collector->imu_acc_vec3_pb.x = acc_x;
  collector->imu_acc_vec3_pb.y = acc_y;
  collector->imu_acc_vec3_pb.z = acc_z;
  collector->imu_gyro_vec3_pb.x = gyro_x;
  collector->imu_gyro_vec3_pb.y = gyro_y;
  collector->imu_gyro_vec3_pb.z = gyro_z;

  imu_pb->angular_velocity = &collector->imu_gyro_vec3_pb;
  imu_pb->linear_acceleration = &collector->imu_acc_vec3_pb;

  size_t len = foxglove__imumeasurement__get_packed_size(imu_pb);

  uint8_t *buffer = RingCollector_get_imu_pb_buffer(collector, len);
  if (!buffer) {
    printf("ERROR! RingCollector_AddIMUMessage, malloc buffer failed\n");
    return -1;
  }

  foxglove__imumeasurement__pack(&collector->imu_pb, buffer);

  bool ok = RingBuffer_Write(rb, buffer, len, collector->imu_channe_id,
                             sequence, logTime, publishTime);
  if (!ok) {
    return -2;
  }
  return 0;
}

int RingCollector_add_tactile_message(
    RingCollector *collector, Foxglove__TactileMeasurement *pb,
    Arnold__Common__Proto__Header *header, uint8_t tactile_index, float_t *data,
    uint64_t data_size, uint32_t sequence, uint64_t logTime,
    uint64_t publishTime, ChannelId channel_id, int rows, int cols) {

  RingBuffer *rb = MessageQueues_GetRingBuffer(collector->mqs, channel_id);

  if (!rb) {
    return -1;
  }

  foxglove__tactile_measurement__init(pb);
  arnold__common__proto__header__init(header);

  header->timestamp = publishTime;
  header->sequence_num = sequence;
  pb->header = header;
  pb->pressure_data = data;
  pb->n_pressure_data = data_size;
  pb->rows = rows;
  pb->cols = cols;

  size_t len = foxglove__tactile_measurement__get_packed_size(pb);

  uint8_t *buffer = NULL;
  if (tactile_index == 0) {
    buffer = RingCollector_get_tactile_left_pb_buffer(collector, len);
  } else if (tactile_index == 1) {
    buffer = RingCollector_get_tactile_right_pb_buffer(collector, len);
  } else {
    printf("ERROR! RingCollector_add_tactile_message, wrong sensor index"
           "channel_id: %d \n",
           channel_id);
    return -1;
  }

  if (!buffer) {
    printf("ERROR! RingCollector_add_tactile_message, malloc buffer failed, "
           "channel_id: %d \n",
           channel_id);
    return -1;
  }

  foxglove__tactile_measurement__pack(pb, buffer);
  bool ok = RingBuffer_Write(rb, buffer, len, channel_id, sequence, logTime,
                             publishTime);
  if (!ok) {
    return -2;
  }
  return 0;
}
int RingCollector_AddTactileLeftMessage(RingCollector *collector, float_t *data,
                                        uint64_t data_size_in_float,
                                        uint32_t sequence, uint64_t logTime,
                                        uint64_t publishTime, int rows,
                                        int cols) {
  return RingCollector_add_tactile_message(
      collector, &collector->tactile_left_pb,
      &collector->tactile_left_header_pb, 0, data, data_size_in_float, sequence,
      logTime, publishTime, collector->tactile_channel_id_left, rows, cols);
}
int RingCollector_AddTactileRightMessage(RingCollector *collector,
                                         float_t *data,
                                         uint64_t data_size_in_float,
                                         uint32_t sequence, uint64_t logTime,
                                         uint64_t publishTime, int rows,
                                         int cols) {
  return RingCollector_add_tactile_message(
      collector, &collector->tactile_right_pb,
      &collector->tactile_right_header_pb, 1, data, data_size_in_float,
      sequence, logTime, publishTime, collector->tactile_channel_id_left, rows,
      cols);
}

int RingCollector_AddMagnetMessage(RingCollector *collector, double_t v,
                                   uint32_t sequence, uint64_t logTime,
                                   uint64_t publishTime) {

  ChannelId channel_id = collector->magnet_channel_id;
  RingBuffer *rb = MessageQueues_GetRingBuffer(collector->mqs, channel_id);
  if (!rb) {
    return -1;
  }

  Foxglove__MagneticEncoderMeasurement *pb = &collector->magnet_pb;
  Arnold__Common__Proto__Header *header = &collector->magnet_header_pb;

  foxglove__magnetic_encoder_measurement__init(pb);
  arnold__common__proto__header__init(header);

  header->timestamp = publishTime;
  header->sequence_num = sequence;
  pb->header = header;
  pb->value = v;

  size_t len = foxglove__magnetic_encoder_measurement__get_packed_size(pb);

  uint8_t *buffer = RingCollector_get_magnet_pb_buffer(collector, len);

  if (!buffer) {
    printf("ERROR! RingCollector_AddMagnetMessage, malloc buffer failed, "
           "channel_id: %d \n",
           channel_id);
    return -1;
  }

  foxglove__magnetic_encoder_measurement__pack(pb, buffer);

  bool ok = RingBuffer_Write(rb, buffer, len, channel_id, sequence, logTime,
                             publishTime);
  if (!ok) {
    return -2;
  }
  return 0;
}

int RingCollector_AddSystemInfoMessage(
    RingCollector *collector, int64_t pid, uint64_t memory_kb, uint64_t rss_kb,
    float_t cpu_percent, float_t memory_percent, uint64_t io_read_bytes_per_sec,
    uint64_t io_write_bytes_per_sec, uint32_t sequence, uint64_t logTime,
    uint64_t publishTime) {
  ChannelId channel_id = collector->system_info_channel_id;
  RingBuffer *rb = MessageQueues_GetRingBuffer(collector->mqs, channel_id);
  if (!rb) {
    printf("ERROR! RingCollector_AddSystemInfoMessage, empty rb \n");
    return -1;
  }

  Foxglove__SystemInfo *pb = &collector->system_info_pb;
  Arnold__Common__Proto__Header *header = &collector->magnet_header_pb;

  foxglove__system_info__init(pb);
  arnold__common__proto__header__init(header);

  header->timestamp = publishTime;
  header->sequence_num = sequence;
  pb->header = header;
  pb->pid = pid;
  pb->memory_kb = memory_kb;
  pb->rss_kb = rss_kb;
  pb->cpu_percent = cpu_percent;
  pb->memory_percent = memory_percent;
  pb->io_read_bytes_per_sec = io_read_bytes_per_sec;
  pb->io_write_bytes_per_sec = io_write_bytes_per_sec;

  size_t len = foxglove__system_info__get_packed_size(pb);

  uint8_t *buffer = RingCollector_get_system_info_pb_buffer(collector, len);

  if (!buffer) {
    printf("ERROR! RingCollector_AddSystemInfoMessage, malloc buffer failed, "
           "channel_id: %d \n",
           channel_id);
    return -1;
  }

  foxglove__system_info__pack(pb, buffer);

  bool ok = RingBuffer_Write(rb, buffer, len, channel_id, sequence, logTime,
                             publishTime);
  if (!ok) {
    return -2;
  }
  return 0;
}
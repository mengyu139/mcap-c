#ifndef RING_COLLECTOR_H
#define RING_COLLECTOR_H

#include <inttypes.h>
#include <math.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "CompressedImage.pb-c.h"
#include "IMUMeasurement.pb-c.h"
#include "MagneticEncoder.pb-c.h"
#include "SystemInfo.pb-c.h"
#include "TactileMeasurement.pb-c.h"
#include "Vector3.pb-c.h"
#include "mcap_writer.h"
#include "message_queue.h"
#include "types.h"
#include "config.h"

typedef struct {
    McapWriter* mcap_writer;
    MessageQueues* mqs;

    // schema ids
    SchemaId imu_schema_id;
    SchemaId magnet_schema_id;
    SchemaId tactile_schema_id;
    SchemaId camera_schema_id;
    SchemaId system_info_schema_id;

    // channel ids
    ChannelId imu_channe_id;
    ChannelId magnet_channel_id;
    ChannelId tactile_channel_id_left;
    ChannelId tactile_channel_id_right;
    ChannelId camera_channel_id_mid;
    ChannelId camera_channel_id_left;
    ChannelId camera_channel_id_right;
    ChannelId system_info_channel_id;

    // pb buffer
    uint8_t* imu_pb_buffer;
    uint8_t* tactile_left_pb_buffer;
    uint8_t* tactile_right_pb_buffer;
    uint8_t* cam0_pb_buffer;
    uint8_t* cam1_pb_buffer;
    uint8_t* cam2_pb_buffer;
    uint8_t* magnet_pb_buffer;
    uint8_t* system_info_pb_buffer;

    uint64_t imu_pb_buffer_size;
    uint64_t tactile_left_pb_buffer_size;
    uint64_t tactile_right_pb_buffer_size;
    uint64_t cam0_pb_buffer_size;
    uint64_t cam1_pb_buffer_size;
    uint64_t cam2_pb_buffer_size;
    uint64_t magnet_pb_buffer_size;
    uint64_t system_info_pb_buffer_size;

    Foxglove__CompressedImage cam0_pb;
    Foxglove__CompressedImage cam1_pb;
    Foxglove__CompressedImage cam2_pb;
    Foxglove__IMUMeasurement imu_pb;
    Foxglove__MagneticEncoderMeasurement magnet_pb;
    Foxglove__TactileMeasurement tactile_left_pb;
    Foxglove__TactileMeasurement tactile_right_pb;
    Foxglove__SystemInfo system_info_pb;

    Arnold__Common__Proto__Header cam0_header_pb;
    Arnold__Common__Proto__Header cam1_header_pb;
    Arnold__Common__Proto__Header cam2_header_pb;
    Arnold__Common__Proto__Header imu_header_pb;
    Arnold__Common__Proto__Header magnet_header_pb;
    Arnold__Common__Proto__Header tactile_left_header_pb;
    Arnold__Common__Proto__Header tactile_right_header_pb;
    Arnold__Common__Proto__Header system_info_header_pb;
    Foxglove__Vector3 imu_gyro_vec3_pb;
    Foxglove__Vector3 imu_acc_vec3_pb;

    // thread
    atomic_int global_close;
    pthread_t p_consumer_thread;
    uint8_t* writer_buffer;

} RingCollector;

RingCollector* RingCollector_Create(uint64_t chunksize, const char* filename);
void RingCollector_Destroy(RingCollector* collector);
int RingCollector_AddCamera0Message(RingCollector* collector, uint8_t* data, uint64_t data_size, uint32_t sequence, uint64_t logTime, uint64_t publishTime);
int RingCollector_AddCamera1Message(RingCollector* collector, uint8_t* data, uint64_t data_size, uint32_t sequence, uint64_t logTime, uint64_t publishTime);
int RingCollector_AddCamera2Message(RingCollector* collector, uint8_t* data, uint64_t data_size, uint32_t sequence, uint64_t logTime, uint64_t publishTime);
int RingCollector_AddIMUMessage(RingCollector* collector, int64_t gyro_x, int64_t gyro_y, int64_t gyro_z, int64_t acc_x, int64_t acc_y, int64_t acc_z, uint32_t sequence, uint64_t logTime, uint64_t publishTime);
int RingCollector_AddTactileLeftMessage(RingCollector* collector, float_t* data, uint64_t data_size_in_float, uint32_t sequence, uint64_t logTime, uint64_t publishTime, int rows, int cols);
int RingCollector_AddTactileRightMessage(RingCollector* collector, float_t* data, uint64_t data_size_in_float, uint32_t sequence, uint64_t logTime, uint64_t publishTime, int rows, int cols);
int RingCollector_AddMagnetMessage(RingCollector* collector, double_t v, uint32_t sequence, uint64_t logTime, uint64_t publishTime);
int RingCollector_AddSystemInfoMessage(RingCollector* collector, int64_t pid, uint64_t memory_kb, uint64_t rss_kb, float_t cpu_percent, float_t memory_percent, uint64_t io_read_bytes_per_sec, uint64_t io_write_bytes_per_sec, uint32_t sequence, uint64_t logTime, uint64_t publishTime);

int RingCollector_add_tactile_message(RingCollector* collector, Foxglove__TactileMeasurement* pb, Arnold__Common__Proto__Header* header, uint8_t tactile_index, float_t* data, uint64_t data_size_in_float, uint32_t sequence, uint64_t logTime, uint64_t publishTime, ChannelId channel_id, int rows, int cols);
int RingCollector_add_camera_message(RingCollector* collector, uint8_t camera_index, uint8_t* data, uint64_t data_size, uint32_t sequence, uint64_t logTime, uint64_t publishTime, ChannelId channel_id);
int RingCollector_register_schemas(RingCollector* collector);
int RingCollector_register_schema(RingCollector* collector, const char* encoding, const char* name, const char* data);
int RingCollector_register_channels(RingCollector* collector);
int RingCollector_register_channel(RingCollector* collector, const char* topic, const char* encoding, SchemaId schema_id);
int RingCollector_add_ringbuffer(RingCollector* collector, ChannelId channel_id, uint64_t size);
int RingCollector_add_ringbuffers(RingCollector* collector);

uint8_t* RingCollector_get_pb_buffer(uint8_t** buffer_ptr,       // 指向 buffer 指针的指针（因为要修改指针的值）
                                     uint64_t* buffer_size_ptr,  // 指向 buffer_size 的指针
                                     uint64_t target_size);
uint8_t* RingCollector_get_cam0_pb_buffer(RingCollector* collector, uint64_t target_size);
uint8_t* RingCollector_get_cam1_pb_buffer(RingCollector* collector, uint64_t target_size);
uint8_t* RingCollector_get_cam2_pb_buffer(RingCollector* collector, uint64_t target_size);
uint8_t* RingCollector_get_imu_pb_buffer(RingCollector* collector, uint64_t target_size);
uint8_t* RingCollector_get_tactile_left_pb_buffer(RingCollector* collector, uint64_t target_size);
uint8_t* RingCollector_get_tactile_right_pb_buffer(RingCollector* collector, uint64_t target_size);
uint8_t* RingCollector_get_magnet_pb_buffer(RingCollector* collector, uint64_t target_size);
uint8_t* RingCollector_get_system_info_pb_buffer(RingCollector* collector, uint64_t target_size);

int RingCollector_launch_consumer(RingCollector* collector);

#endif
#include "collector.h"
#include "mcap_writer.h"
#include "message_queue.h"
#include "ring_buffer.h"
#include "status.h"
#include "types.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const char *Encoding = "protobuf";

int RingCollector_register_schemas(RingCollector *collector) {
  const char *data = "x";
  SchemaId schema_id;

  schema_id = RingCollector_register_schema(collector, Encoding,
                                            "foxglove.CompressedImage", data);
  if (schema_id == 0) {
    return -1;
  }
  collector->camera_schema_id = schema_id;

  schema_id = RingCollector_register_schema(collector, Encoding,
                                            "foxglove.IMUMeasurement", data);
  if (schema_id == 0) {
    return -1;
  }
  collector->imu_schema_id = schema_id;

  schema_id = RingCollector_register_schema(
      collector, Encoding, "foxglove.TactileMeasurement", data);
  if (schema_id == 0) {
    return -1;
  }
  collector->tactile_schema_id = schema_id;

  schema_id = RingCollector_register_schema(
      collector, Encoding, "foxglove.MagneticEncoderMeasurement", data);
  if (schema_id == 0) {
    return -1;
  }
  collector->magnet_schema_id = schema_id;

  schema_id = RingCollector_register_schema(collector, Encoding,
                                            "foxglove.SystemInfo", data);
  if (schema_id == 0) {
    return -1;
  }
  collector->system_info_schema_id = schema_id;

  return 0;
}

int RingCollector_register_schema(RingCollector *collector,
                                  const char *encoding, const char *name,
                                  const char *data) {
  if (!collector || !collector->mcap_writer) {
    return -1;
  }

  Schema *schema = Schema_Create();
  if (!schema) {
    printf("ERROR create schema failed\n");
    return -1;
  }
  Schema_SetEncoding(schema, encoding);
  Schema_SetName(schema, name);
  Schema_SetData(schema, data);

  McapWriter_AddSchema(collector->mcap_writer, schema);
  SchemaId schema_id = schema->id;

  Schema_Destroy(schema);
  printf("register schema id: %d, name: %s \n", schema_id, name);
  return schema_id;
}

int RingCollector_register_channels(RingCollector *collector) {
  int channel_id;
  channel_id =
      RingCollector_register_channel(collector, "/robot0/sensor/tactile_left",
                                     Encoding, collector->tactile_schema_id);
  if (channel_id < 0) {
    return -1;
  }
  collector->tactile_channel_id_left = channel_id;

  channel_id =
      RingCollector_register_channel(collector, "/robot0/sensor/tactile_right",
                                     Encoding, collector->tactile_schema_id);
  if (channel_id < 0) {
    return -1;
  }
  collector->tactile_channel_id_right = channel_id;

  channel_id = RingCollector_register_channel(
      collector, "/robot0/sensor/camera0/compressed", Encoding,
      collector->camera_schema_id);
  if (channel_id < 0) {
    return -1;
  }
  collector->camera_channel_id_mid = channel_id;

  channel_id = RingCollector_register_channel(
      collector, "/robot0/sensor/camera1/compressed", Encoding,
      collector->camera_schema_id);
  if (channel_id < 0) {
    return -1;
  }
  collector->camera_channel_id_left = channel_id;

  channel_id = RingCollector_register_channel(
      collector, "/robot0/sensor/camera2/compressed", Encoding,
      collector->camera_schema_id);
  if (channel_id < 0) {
    return -1;
  }
  collector->camera_channel_id_right = channel_id;

  channel_id = RingCollector_register_channel(
      collector, "/robot0/sensor/magnetic_encoder", Encoding,
      collector->magnet_schema_id);
  if (channel_id < 0) {
    return -1;
  }
  collector->magnet_channel_id = channel_id;

  channel_id = RingCollector_register_channel(
      collector, "/robot0/sensor/imu", Encoding, collector->imu_schema_id);
  if (channel_id < 0) {
    return -1;
  }
  collector->imu_channe_id = channel_id;

  channel_id =
      RingCollector_register_channel(collector, "/robot0/system_info", Encoding,
                                     collector->system_info_schema_id);
  if (channel_id < 0) {
    return -1;
  }
  collector->system_info_channel_id = channel_id;

  return 0;
}

int RingCollector_register_channel(RingCollector *collector, const char *topic,
                                   const char *encoding, SchemaId schema_id) {
  ChannelId channel_id;
  if (!collector) {
    return -1;
  }
  Channel *channel = Channel_Create((char *)topic, (char *)encoding, schema_id);
  if (!channel) {
    printf("ERROR create channel failed\n");
    return -1;
  }
  McapWriter_AddChannel(collector->mcap_writer, channel);

  channel_id = channel->id;
  Channel_Destroy(channel);

  printf("register channel id: %d, topic: %s \n", channel_id, topic);
  return channel_id;
}

int RingCollector_add_ringbuffers(RingCollector *collector) {
  int code = 0;
  code = RingCollector_add_ringbuffer(
      collector, collector->camera_channel_id_left,
      Camera_Data_Protobuf_Max_Size * RB_Cam_Frame_Max_Num);
  if (code != 0) {
    return code;
  }

  code = RingCollector_add_ringbuffer(
      collector, collector->camera_channel_id_mid,
      Camera_Data_Protobuf_Max_Size * RB_Cam_Frame_Max_Num);
  if (code != 0) {
    return code;
  }

  code = RingCollector_add_ringbuffer(
      collector, collector->camera_channel_id_right,
      Camera_Data_Protobuf_Max_Size * RB_Cam_Frame_Max_Num);
  if (code != 0) {
    return code;
  }

  code = RingCollector_add_ringbuffer(
      collector, collector->tactile_channel_id_left,
      Tactile_Sensor_Data_Protobuf_Max_Size * RB_Tactile_Frame_Max_Num);
  if (code != 0) {
    return code;
  }

  code = RingCollector_add_ringbuffer(
      collector, collector->tactile_channel_id_right,
      Tactile_Sensor_Data_Protobuf_Max_Size * RB_Tactile_Frame_Max_Num);
  if (code != 0) {
    return code;
  }

  code = RingCollector_add_ringbuffer(collector, collector->imu_channe_id,
                                      IMU_Sensor_Data_Protobuf_Max_Size *
                                          RB_IMU_Frame_Max_Num);
  if (code != 0) {
    return code;
  }

  code = RingCollector_add_ringbuffer(
      collector, collector->magnet_channel_id,
      Magnet_Encoder_Sensor_Data_Protobuf_Max_Size * RB_Mag_Frame_Max_Num);
  if (code != 0) {
    return code;
  }

  code = RingCollector_add_ringbuffer(
      collector, collector->system_info_channel_id,
      System_Info_Data_Protobuf_Max_Size * RB_System_Frame_Max_Num);
  if (code != 0) {
    return code;
  }

  return 0;
}

int RingCollector_add_ringbuffer(RingCollector *collector, ChannelId channel_id,
                                 uint64_t size) {
  if (!collector) {
    return -1;
  }

  int code = MessageQueues_AddRingBuffer(collector->mqs, channel_id, size);
  if (code != 0) {
    return code;
  }
  return 0;
}

uint8_t *RingCollector_get_pb_buffer(
    uint8_t **buffer_ptr,      // 指向 buffer 指针的指针（因为要修改指针的值）
    uint64_t *buffer_size_ptr, // 指向 buffer_size 的指针
    uint64_t target_size) {
  if (*buffer_size_ptr < target_size) {
    uint8_t *new_data = (uint8_t *)realloc(*buffer_ptr, target_size);
    if (!new_data) {
      return NULL;
    }
    *buffer_ptr = new_data;
    *buffer_size_ptr = target_size;
  }
  return *buffer_ptr;
}

uint8_t *RingCollector_get_cam0_pb_buffer(RingCollector *collector,
                                          uint64_t target_size) {
  return RingCollector_get_pb_buffer(
      &collector->cam0_pb_buffer, &collector->cam0_pb_buffer_size, target_size);
}

uint8_t *RingCollector_get_cam1_pb_buffer(RingCollector *collector,
                                          uint64_t target_size) {
  return RingCollector_get_pb_buffer(
      &collector->cam1_pb_buffer, &collector->cam1_pb_buffer_size, target_size);
}

uint8_t *RingCollector_get_cam2_pb_buffer(RingCollector *collector,
                                          uint64_t target_size) {
  return RingCollector_get_pb_buffer(
      &collector->cam2_pb_buffer, &collector->cam2_pb_buffer_size, target_size);
}

uint8_t *RingCollector_get_imu_pb_buffer(RingCollector *collector,
                                         uint64_t target_size) {
  return RingCollector_get_pb_buffer(
      &collector->imu_pb_buffer, &collector->imu_pb_buffer_size, target_size);
}

uint8_t *RingCollector_get_tactile_left_pb_buffer(RingCollector *collector,
                                                  uint64_t target_size) {
  return RingCollector_get_pb_buffer(&collector->tactile_left_pb_buffer,
                                     &collector->tactile_left_pb_buffer_size,
                                     target_size);
}

uint8_t *RingCollector_get_tactile_right_pb_buffer(RingCollector *collector,
                                                   uint64_t target_size) {
  return RingCollector_get_pb_buffer(&collector->tactile_right_pb_buffer,
                                     &collector->tactile_right_pb_buffer_size,
                                     target_size);
}

uint8_t *RingCollector_get_magnet_pb_buffer(RingCollector *collector,
                                            uint64_t target_size) {
  return RingCollector_get_pb_buffer(&collector->magnet_pb_buffer,
                                     &collector->magnet_pb_buffer_size,
                                     target_size);
}

uint8_t *RingCollector_get_system_info_pb_buffer(RingCollector *collector,
                                                 uint64_t target_size) {
  return RingCollector_get_pb_buffer(&collector->system_info_pb_buffer,
                                     &collector->system_info_pb_buffer_size,
                                     target_size);
}
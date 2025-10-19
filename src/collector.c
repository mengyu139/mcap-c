#include "collector.h"
#include "IMUMeasurement.pb-c.h"
#include "MagneticEncoder.pb-c.h"
#include "TactileMeasurement.pb-c.h"
#include "header.pb-c.h"
#include "mcap_writer.h"
#include "message_queue.h"
#include "ring_buffer.h"
#include "status.h"
#include "types.h"
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

RingCollector *RingCollector_Create(uint64_t chunksize, const char *filename) {
  McapWriter *mcap_writer = McapWriter_Create();
  if (!mcap_writer) {
    return NULL;
  }

  Status status = McapWriter_Open(mcap_writer, filename, chunksize);
  if (!Status_ok(status)) {
    McapWriter_Destroy(mcap_writer);
    return NULL;
  }

  MessageQueues *mqs = MessageQueues_Create();
  if (!mqs) {
    McapWriter_Destroy(mcap_writer);
    return NULL;
  }

  RingCollector *collector = (RingCollector *)malloc(sizeof(RingCollector));
  if (!collector) {
    McapWriter_Destroy(mcap_writer);
    MessageQueues_Destroy(mqs);
    return NULL;
  }

  collector->mcap_writer = mcap_writer;
  collector->mqs = mqs;

  if (RingCollector_register_schemas(collector) != 0) {
    RingCollector_Destroy(collector);
    return NULL;
  }

  if (RingCollector_register_channels(collector) != 0) {
    RingCollector_Destroy(collector);
    return NULL;
  }

  if (RingCollector_add_ringbuffers(collector) != 0) {
    RingCollector_Destroy(collector);
    return NULL;
  }

  collector->cam0_pb_buffer_size = Camera_Data_Protobuf_Max_Size;
  collector->cam0_pb_buffer = malloc(collector->cam0_pb_buffer_size);

  collector->cam1_pb_buffer_size = Camera_Data_Protobuf_Max_Size;
  collector->cam1_pb_buffer = malloc(collector->cam1_pb_buffer_size);

  collector->cam2_pb_buffer_size = Camera_Data_Protobuf_Max_Size;
  collector->cam2_pb_buffer = malloc(collector->cam2_pb_buffer_size);

  collector->tactile_left_pb_buffer_size = Tactile_Sensor_Data_Protobuf_Max_Size;
  collector->tactile_left_pb_buffer =
      malloc(collector->tactile_left_pb_buffer_size);

  collector->tactile_right_pb_buffer_size = Tactile_Sensor_Data_Protobuf_Max_Size;
  collector->tactile_right_pb_buffer =
      malloc(collector->tactile_right_pb_buffer_size);

  collector->imu_pb_buffer_size = IMU_Sensor_Data_Protobuf_Max_Size;
  collector->imu_pb_buffer = malloc(collector->imu_pb_buffer_size);

  collector->magnet_pb_buffer_size = Magnet_Encoder_Sensor_Data_Protobuf_Max_Size;
  collector->magnet_pb_buffer = malloc(collector->magnet_pb_buffer_size);

  collector->system_info_pb_buffer_size = System_Info_Data_Protobuf_Max_Size;
  collector->system_info_pb_buffer =
      malloc(collector->system_info_pb_buffer_size);

  if (!collector->cam0_pb_buffer) {
    RingCollector_Destroy(collector);
    return NULL;
  }

  if (!collector->cam1_pb_buffer) {
    RingCollector_Destroy(collector);
    return NULL;
  }

  if (!collector->cam2_pb_buffer) {
    RingCollector_Destroy(collector);
    return NULL;
  }

  if (!collector->tactile_left_pb_buffer) {
    RingCollector_Destroy(collector);
    return NULL;
  }

  if (!collector->tactile_right_pb_buffer) {
    RingCollector_Destroy(collector);
    return NULL;
  }

  if (!collector->imu_pb_buffer) {
    RingCollector_Destroy(collector);
    return NULL;
  }

  if (!collector->magnet_pb_buffer) {
    RingCollector_Destroy(collector);
    return NULL;
  }
  if (!collector->system_info_pb_buffer) {
    RingCollector_Destroy(collector);
    return NULL;
  }

  foxglove__compressed_image__init(&(collector->cam0_pb));
  foxglove__compressed_image__init(&(collector->cam1_pb));
  foxglove__compressed_image__init(&(collector->cam2_pb));
  foxglove__imumeasurement__init(&collector->imu_pb);
  foxglove__tactile_measurement__init(&collector->tactile_left_pb);
  foxglove__tactile_measurement__init(&collector->tactile_right_pb);
  foxglove__magnetic_encoder_measurement__init(&collector->magnet_pb);
  foxglove__system_info__init(&collector->system_info_pb);

  arnold__common__proto__header__init(&collector->cam0_header_pb);
  arnold__common__proto__header__init(&collector->cam1_header_pb);
  arnold__common__proto__header__init(&collector->cam2_header_pb);
  arnold__common__proto__header__init(&collector->imu_header_pb);
  arnold__common__proto__header__init(&collector->magnet_header_pb);
  arnold__common__proto__header__init(&collector->tactile_left_header_pb);
  arnold__common__proto__header__init(&collector->tactile_right_header_pb);
  arnold__common__proto__header__init(&collector->system_info_header_pb);

  atomic_store(&collector->global_close, 0);

  collector->writer_buffer = malloc(Mcap_Write_Buffer_Max_Size);
  if(!collector->writer_buffer){
    printf("malloc collector->writer_buffer failed \n");
    RingCollector_Destroy(collector);
    return NULL;
  }
  // collector->tmp_buffer =  malloc(1024 * 1024 * 2);

  // launch consumer thread
  printf("try RingCollector_launch_consumer ... \n");
  int code = RingCollector_launch_consumer(collector);
  if (code != 0) {
    printf("ERROR! RingCollector_launch_consumer failed, code:%d\n", code);
    RingCollector_Destroy(collector);
    return NULL;
  }
  printf("RingCollector_launch_consumer success\n");

  return collector;
}

void RingCollector_Destroy(RingCollector *collector) {
  if (!collector) {
    return;
  }

  // close consumer
  atomic_store(&collector->global_close, 1);
  usleep(1000 * 500);
  pthread_join(collector->p_consumer_thread, NULL);

  if (collector->mcap_writer) {
    McapWriter_Destroy(collector->mcap_writer);
  }
  if (collector->mqs) {
    MessageQueues_Destroy(collector->mqs);
  }

  if (collector->cam0_pb_buffer) {
    free(collector->cam0_pb_buffer);
  }
  if (collector->cam1_pb_buffer) {
    free(collector->cam1_pb_buffer);
  }
  if (collector->cam2_pb_buffer) {
    free(collector->cam2_pb_buffer);
  }
  if (collector->imu_pb_buffer) {
    free(collector->imu_pb_buffer);
  }
  if (collector->tactile_left_pb_buffer) {
    free(collector->tactile_left_pb_buffer);
  }
  if (collector->tactile_right_pb_buffer) {
    free(collector->tactile_right_pb_buffer);
  }
  if (collector->magnet_pb_buffer) {
    free(collector->magnet_pb_buffer);
  }
  if (collector->writer_buffer) {
    free(collector->writer_buffer);
  }
  if (collector->system_info_pb_buffer) {
    free(collector->system_info_pb_buffer);
  }

  // if( collector->tmp_buffer ){
  //   free( collector->tmp_buffer );
  // }

  free(collector);
}

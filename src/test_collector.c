#include "test_collector.h"
#include "collector.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

void *_producer_imu(void *p_params) {
  RingCollector *params = (RingCollector *)p_params;
  // uint8_t *buffer = malloc(10000);

  int write_success = 0;
  int write_failed = 0;
  for (uint64_t i = 0; i < 1000; i++) {
    uint64_t log_time = 0 + (i + 1) * 100000000; // 100ms
    int code = RingCollector_AddIMUMessage(params, 1, 2, 3, 4, 5, 6, i,
                                           log_time, log_time);
    if (code != 0) {
      write_failed += 1;
      printf("_producer_imu seq: %ld, write failed, code:%d\n", i, code);
    } else {
      write_success += 1;
      //   printf("seq: %ld, write success, code:%d\n", i, code);
    }
    usleep(1000 * 10);
  }

  printf("Exit _producer_imu ..., write_success: %d, write_failed: %d\n",
         write_success, write_failed);

  return NULL;
}

void *_producer_cam0(void *p_params) {
  RingCollector *params = (RingCollector *)p_params;
  uint8_t *buffer = malloc(10000);
  for (int i = 0; i < 1000; i++) {
    buffer[i] = i;
  }

  int write_success = 0;
  int write_failed = 0;
  for (uint64_t i = 0; i < 1000; i++) {
    uint64_t log_time = 0 + (i + 1) * 100000000; // 100ms

    int code = RingCollector_AddCamera0Message(params, buffer, 1000, i,
                                               log_time, log_time);
    if (code != 0) {
      write_failed += 1;
      printf("_producer_cam0 seq: %ld, write failed, code:%d\n", i, code);
    } else {
      write_success += 1;
      //   printf("seq: %ld, write success, code:%d\n", i, code);
    }
    usleep(1000 * 10);
  }

  printf("Exit _producer_cam0 ..., write_success: %d, write_failed: %d\n",
         write_success, write_failed);

  free(buffer);
  return NULL;
}

void *_producer_mag(void *p_params) {
  RingCollector *params = (RingCollector *)p_params;
  uint8_t *buffer = malloc(10000);

  int write_success = 0;
  int write_failed = 0;
  for (uint64_t i = 0; i < 1000; i++) {
    uint64_t log_time = 0 + (i + 1) * 100000000; // 100ms

    int code = RingCollector_AddMagnetMessage(params, i, i, log_time, log_time);
    if (code != 0) {
      write_failed += 1;
      printf("_producer_mag seq: %ld, write failed, code:%d\n", i, code);
    } else {
      write_success += 1;
      //   printf("seq: %ld, write success, code:%d\n", i, code);
    }
    usleep(1000 * 10);
  }

  printf("Exit _producer_mag ..., write_success: %d, write_failed: %d\n",
         write_success, write_failed);

  free(buffer);
  return NULL;
}

void *_producer_tac(void *p_params) {
  RingCollector *params = (RingCollector *)p_params;
  float_t *buffer = malloc(1000 * sizeof(float_t));

  int write_success = 0;
  int write_failed = 0;
  for (uint64_t i = 0; i < 1000; i++) {
    uint64_t log_time = 0 + (i + 1) * 100000000; // 100ms

    int code = RingCollector_AddTactileLeftMessage(params, buffer, 96, i,
                                                   log_time, log_time, 12, 8);
    if (code != 0) {
      write_failed += 1;
      printf("_producer_tac seq: %ld, write failed, code:%d\n", i, code);
    } else {
      write_success += 1;
      //   printf("seq: %ld, write success, code:%d\n", i, code);
    }
    usleep(1000 * 10);
  }

  printf("Exit _producer_tac ..., write_success: %d, write_failed: %d\n",
         write_success, write_failed);

  free(buffer);
  return NULL;
}

void *_producer_sys(void *p_params) {
  RingCollector *params = (RingCollector *)p_params;
  float_t *buffer = malloc(1000 * sizeof(float_t));

  int write_success = 0;
  int write_failed = 0;
  for (uint64_t i = 0; i < 1000; i++) {
    uint64_t log_time = 0 + (i + 1) * 100000000; // 100ms

    int code = RingCollector_AddSystemInfoMessage(
        params, 0, 1024, 1024, 0.1, 0.1, 10240, 10240, i, log_time, log_time);
    if (code != 0) {
      write_failed += 1;
      printf("_producer_sys seq: %ld, write failed, code:%d\n", i, code);
    } else {
      write_success += 1;
      //   printf("seq: %ld, write success, code:%d\n", i, code);
    }
    usleep(1000 * 10);
  }

  printf("Exit _producer_sys ..., write_success: %d, write_failed: %d\n",
         write_success, write_failed);

  free(buffer);
  return NULL;
}

void test_collector() {
  pthread_t p_imu, p_cam0, p_mag, p_tac, p_sys;

  RingCollector *collector = RingCollector_Create(1024 * 1024, "test.mcap");
  if (!collector) {
    printf("ERROR RingCollector_Create failed\n");
    return;
  }

  int code;

  code = pthread_create(&p_imu, NULL, _producer_imu, (void *)(collector));
  if (code != 0) {
    printf("ERROR pthread_create _producer_imu failed, code:%d\n", code);
    RingCollector_Destroy(collector);
    return;
  }

  code = pthread_create(&p_cam0, NULL, _producer_cam0, (void *)(collector));
  if (code != 0) {
    printf("ERROR pthread_create _producer_cam0 failed, code:%d\n", code);
    RingCollector_Destroy(collector);
    return;
  }

  code = pthread_create(&p_mag, NULL, _producer_mag, (void *)(collector));
  if (code != 0) {
    printf("ERROR pthread_create _producer_cam0 failed, code:%d\n", code);
    RingCollector_Destroy(collector);
    return;
  }

  code = pthread_create(&p_tac, NULL, _producer_tac, (void *)(collector));
  if (code != 0) {
    printf("ERROR pthread_create _producer_tac failed, code:%d\n", code);
    RingCollector_Destroy(collector);
    return;
  }

  code = pthread_create(&p_sys, NULL, _producer_sys, (void *)(collector));
  if (code != 0) {
    printf("ERROR pthread_create _producer_sys failed, code:%d\n", code);
    RingCollector_Destroy(collector);
    return;
  }

  pthread_join(p_imu, NULL);
  pthread_join(p_cam0, NULL);
  pthread_join(p_mag, NULL);
  pthread_join(p_tac, NULL);
  pthread_join(p_sys, NULL);

  RingCollector_Destroy(collector);
}
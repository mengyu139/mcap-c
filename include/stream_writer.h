#ifndef STREAM_WRITER_H
#define STREAM_WRITER_H

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
  uint64_t size_;
} StreamWriter;

StreamWriter *StreamWriter_Create();
void StreamWriter_Destroy(StreamWriter *stream_writer);

#endif
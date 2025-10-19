#ifndef FILE_WRITER_H
#define FILE_WRITER_H

#include "crc32.h"
#include "status.h"
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct {
  uint64_t size_;
  FILE *file_;
  bool crcEnabled;
  uint32_t crc_;
  uint32_t* crc_table;
} FileWriter;

FileWriter *FileWriter_Create();
void FileWriter_Destroy(FileWriter *file_writer);
Status FileWriter_Open(FileWriter *file_writer, const char *filename);

uint32_t FileWriter_Crc(FileWriter *file_writer);
void FileWriter_Write(FileWriter *file_writer, uint8_t *data, uint64_t size);
void FileWriter_ResetCrc(FileWriter *file_writer);

void FileWriter_HandleWrite(FileWriter *file_writer, const uint8_t *data,
                            uint64_t size);
void FileWriter_Flush(FileWriter *file_writer);
void FileWriter_End(FileWriter *file_writer);
uint64_t FileWriter_Size(FileWriter *file_writer);

#endif // FILE_WRITER_H
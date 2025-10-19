#include "file_writer.h"
#include "crc32.h"
#include <stdint.h>
#include <stdlib.h>

FileWriter *FileWriter_Create() {
  uint32_t* crc_table = CRC32Table_Create();
  if(!crc_table){
    return NULL;
  }

  FileWriter *writer = (FileWriter *)malloc(sizeof(FileWriter));
  if (!writer) {
    return NULL;
  }
  writer->size_ = 0;
  writer->file_ = NULL;
  writer->crc_ = 0xffffffff;

  writer->crcEnabled = true;
  writer->crc_table = crc_table;
  return writer;
}

void FileWriter_Destroy(FileWriter *file_writer) {
  if (file_writer == NULL) {
    return;
  }
  if(file_writer->crc_table){
    CRC32Table_Destroy(file_writer->crc_table);
  }
  if (file_writer->file_ != NULL) {
    fclose(file_writer->file_);
    file_writer->file_ = NULL;
  }
  file_writer->size_ = 0;
  free(file_writer);
}

Status FileWriter_Open(FileWriter *file_writer, const char *filename) {
  Status status = StatusStruct_default();

  if (!file_writer) {
    status.code = EmptyPointer;
    return status;
  }

  if (!filename) {
    status.code = InvalidFile;
    return status;
  }

  file_writer->file_ = fopen(filename, "wb");
  if (!file_writer->file_) {
    status.code = OpenFailed;
    return status;
  }

  return status;
}

uint32_t FileWriter_Crc(FileWriter *file_writer) {
  uint32_t crc32 = 0;
  if (file_writer->crcEnabled) {
    crc32 = crc32Final(file_writer->crc_);
  }
  return crc32;
}

void FileWriter_Write(FileWriter *file_writer, uint8_t *data, uint64_t size) {
  if (file_writer->crcEnabled) {
    file_writer->crc_ = crc32Update(file_writer->crc_table, file_writer->crc_, data, size);
  }
  FileWriter_HandleWrite(file_writer, data, size);
}

void FileWriter_ResetCrc(FileWriter *file_writer) {
  file_writer->crc_ = 0xffffffff;
}

void FileWriter_HandleWrite(FileWriter *file_writer, const uint8_t *data,
                            uint64_t size) {
  fwrite(data, 1, size, file_writer->file_);
  file_writer->size_ += size;
}

void FileWriter_Flush(FileWriter *file_writer) {
  if (file_writer->file_) {
    fflush(file_writer->file_);
  }
}

void FileWriter_End(FileWriter *file_writer) {
  if (file_writer->file_) {
    fclose(file_writer->file_);
    file_writer->file_ = NULL;
  }
  file_writer->size_ = 0;
}

uint64_t FileWriter_Size(FileWriter *file_writer) { return file_writer->size_; }

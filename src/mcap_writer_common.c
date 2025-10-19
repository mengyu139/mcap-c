#include "mcap_writer.h"
#include "types.h"
#include <math.h>

void McapWriter_WriteUint64(FileWriter *file_writer,
                            uint64_t v) {
  FileWriter_Write(file_writer, (uint8_t *)&v, sizeof(v));
}
void McapWriter_WriteUint32(FileWriter *file_writer,
                            uint32_t v) {
  FileWriter_Write(file_writer, (uint8_t *)&v, sizeof(v));
}
void McapWriter_WriteUint16(FileWriter *file_writer,
                            uint16_t v) {
  FileWriter_Write(file_writer, (uint8_t *)&v, sizeof(v));
}

void McapWriter_WriteUint8(FileWriter *file_writer,
                           uint8_t v) {
  FileWriter_Write(file_writer, (uint8_t *)&v, sizeof(v));
}

void McapWriter_WriteUtstring(FileWriter *file_writer,
                              UT_string *s) {
  McapWriter_WriteUint32(file_writer, (uint32_t)utstring_len(s));
  FileWriter_Write(file_writer, (uint8_t *)utstring_body(s), utstring_len(s));
}

void McapWriter_WriteArray(FileWriter *file_writer,
                           uint8_t *data, uint64_t size) {
  FileWriter_Write(file_writer, data, size);
}

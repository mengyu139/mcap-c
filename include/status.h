#ifndef STATUS_H
#define STATUS_H
#include <stdbool.h>

enum StatusCode {
  Success = 0,
  NotOpen,
  InvalidSchemaId,
  InvalidChannelId,
  FileTooSmall,
  ReadFailed,
  MagicMismatch,
  InvalidFile,
  InvalidRecord,
  InvalidOpCode,
  InvalidChunkOffset,
  InvalidFooter,
  DecompressionFailed,
  DecompressionSizeMismatch,
  UnrecognizedCompression,
  OpenFailed,
  MissingStatistics,
  InvalidMessageReadOptions,
  NoMessageIndexesAvailable,
  UnsupportedCompression,
  EmptyPointer,
  Other,
};

typedef struct  {
  enum StatusCode code;
}Status;


Status StatusStruct_default(void);

bool Status_ok(Status status);

#endif
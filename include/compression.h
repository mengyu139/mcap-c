#ifndef COMPRESSION_H
#define COMPRESSION_H

enum CompressionType {
  CompressionNone = 0,
  CompressionLz4,
  CompressionZstd,
};

enum CompressionLevel {
  CompressionFastest,
  CompressionFast,
  CompressionDefault,
  CompressionSlow,
  CompressionSlowest,
};

#endif
#ifndef MESSAGE_PRODUCER_H
#define MESSAGE_PRODUCER_H

#include <stdatomic.h>
#include "ring_buffer.h"

typedef struct {
    RingBuffer* rb;
    atomic_int count;
} MessageProducer;




#endif
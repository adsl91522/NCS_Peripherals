/*     _____                _        __     _
 *    /__   \_ __ __ _  ___| | __ /\ \ \___| |_
 *      / /\/ '__/ _` |/ __| |/ //  \/ / _ \ __|
 *     / /  | | | (_| | (__|   '/ /\  /  __/ |_
 *     \_\  |_|  \__,_|\___|_|\_\_\ \_\\___|\__|
 *
 * Copyright (c) 2016-2017 Trackio International AG
 * All rights reserved.
 *
 */

#ifndef _bitstream_h_
#define _bitstream_h_

#include <stdint.h>

typedef struct
{
    const unsigned char *buf;
    unsigned int bits;  // number of bits available in current byte
    unsigned int bytes; // number of bytes left in buffer
    unsigned char current;
} bitstream;

void bits_init(bitstream *bs, const unsigned char *buf, unsigned int n);

uint32_t bits_left(bitstream *bs);
uint32_t bits_uget(bitstream *bs, unsigned int nbits);
int32_t bits_sget(bitstream *bs, unsigned int nbits);

#endif

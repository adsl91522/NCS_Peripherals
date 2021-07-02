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

#include "bitstream.h"

// bitstream (compatible with Python's bitstring module)
// --> bits and bytes are most-significant bits first
// --> thus we are consuming from the left

void bits_init(bitstream *bs, const unsigned char *buf, unsigned int n)
{
    bs->buf = buf;
    bs->bits = 0;
    bs->bytes = n;
}

uint32_t bits_left(bitstream *bs)
{
    return bs->bytes * 8 + bs->bits;
}

uint32_t bits_uget(bitstream *bs, unsigned int nbits)
{
    uint32_t v = 0;
    while (nbits > 0)
    {
        // replenish if all consumed
        if (bs->bits == 0)
        {
            if (bs->bytes != 0)
            {
                bs->current = *bs->buf++;
                bs->bytes -= 1;
            }
            bs->bits = 8;
        }
        // determine amount of bits to consume
        unsigned int n = nbits;
        if (n > bs->bits)
        {
            n = bs->bits;
        }
        // consume bits
        v = (v << n) | (bs->current >> (8 - n));
        bs->current <<= n;
        bs->bits -= n;
        nbits -= n;
    }
    return v;
}

int32_t bits_sget(bitstream *bs, unsigned int nbits)
{
    uint32_t v = bits_uget(bs, nbits);
    if (nbits < 32 && (v & (1 << (nbits - 1))))
    {
        // sign extend
        v |= (~0 << nbits);
    }
    return (int32_t)v;
}

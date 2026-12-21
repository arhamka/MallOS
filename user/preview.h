#pragma once
#include <stdint.h>
// Shared 24 by 16 synthetic preview palette, high nibble first.
static const uint32_t preview_ink[16]={
    0x0b1220,0x075264,0x146675,0x239b9c,0x55b2ae,0x9adfc8,0x224374,
    0x295397,0x3875ad,0x588ec2,0x89acd0,0x58427f,0x7966b1,0xa99ace,0xc6b7dc,0xe6edf7
};
static inline uint32_t preview_pixel(const uint8_t *pixels,unsigned i) {
    unsigned v=pixels[i/2];
    return preview_ink[i&1 ? v&15:v>>4];
}

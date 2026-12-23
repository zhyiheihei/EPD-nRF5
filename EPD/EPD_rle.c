#include "EPD_rle.h"

uint32_t EPD_RleDecompress(const uint8_t* src, uint32_t src_len, uint32_t* src_pos, uint8_t* dst, uint32_t dst_len) {
    uint32_t dst_pos = 0;
    while (*src_pos < src_len && dst_pos < dst_len) {
        uint8_t control = src[*src_pos];
        if (control & 0x80) {
            uint32_t count = (control & 0x7F) + 3;
            if (*src_pos + 1 >= src_len) break;
            if (dst_pos + count > dst_len) break;
            uint8_t value = src[*src_pos + 1];
            *src_pos += 2;
            for (uint32_t i = 0; i < count; i++) dst[dst_pos++] = value;
        } else {
            uint32_t count = control + 1;
            if (*src_pos + 1 + count > src_len) break;
            if (dst_pos + count > dst_len) break;
            (*src_pos)++;
            for (uint32_t i = 0; i < count; i++) dst[dst_pos++] = src[(*src_pos)++];
        }
    }
    return dst_pos;
}

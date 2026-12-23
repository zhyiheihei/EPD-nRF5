#ifndef __EPD_RLE_H__
#define __EPD_RLE_H__

#include <stdint.h>

/**
 * @brief 解压一段 RLE 码流。
 *
 * 编码格式（与 html/js/rle.js、EPD-Dashboard 的 protocol.py 字节一致）：
 * - `control & 0x80`：重复码，把后 1 字节重复 `(control & 0x7F) + 3` 次（3–130）
 * - 否则：字面码，后跟 `control + 1` 字节原文（1–128）
 *
 * 只在码边界停：半个码留在 src_pos 处，由调用方决定是否算错。
 *
 * @param[in]     src      码流起始地址
 * @param[in]     src_len  码流总长度
 * @param[in,out] src_pos  入口为已消费位置，返回时指向未消费的第一个字节
 * @param[out]    dst      输出缓冲
 * @param[in]     dst_len  输出缓冲长度
 * @return 实际写入 dst 的字节数
 */
uint32_t EPD_RleDecompress(const uint8_t* src, uint32_t src_len, uint32_t* src_pos, uint8_t* dst, uint32_t dst_len);

#endif

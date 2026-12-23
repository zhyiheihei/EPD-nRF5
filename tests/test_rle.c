// 固件 RLE 解压（EPD/EPD_rle.c）的宿主机单测。
// 小样本覆盖码型与错误路径；大样本（380B 文字位图）直接来自网页参考实现
// html/js/rle.js 的编码结果（tests/rle_vectors.h，由 gen_rle_vectors.js 生成），
// 逐帧按固件 DASH_BITMAP 的 offset 语义拼接，验证解压后与原始位图字节一致。
#include <stdio.h>
#include <string.h>

#include "EPD_rle.h"
#include "rle_vectors.h"

static int failures;

static void check(const char* name, int ok) {
    printf("%s %s\n", ok ? "ok  " : "FAIL", name);
    if (!ok) failures++;
}

// 单帧解码：要求码流刚好用完，输出与期望一致
static int decode_matches(const uint8_t* codes, uint32_t codes_len, const uint8_t* expected, uint32_t expected_len) {
    uint8_t out[256];
    uint32_t pos = 0;
    uint32_t len = EPD_RleDecompress(codes, codes_len, &pos, out, sizeof(out));
    if (pos != codes_len) return 0;
    if (len != expected_len) return 0;
    return len == 0 || memcmp(out, expected, len) == 0;
}

// 解码后应因“溢出/半个码”停在码边界：pos < codes_len 或输出不足
static int decode_stops_partial(const uint8_t* codes, uint32_t codes_len, uint32_t dst_len, uint32_t expect_len,
                                uint32_t expect_pos) {
    uint8_t out[256];
    uint32_t pos = 0;
    uint32_t len = EPD_RleDecompress(codes, codes_len, &pos, out, dst_len);
    return len == expect_len && pos == expect_pos;
}

int main(void) {
    // 5 个 0xFF：重复码 0x80|(5-3) + 值
    static const uint8_t repeat5_codes[] = {0x82, 0xff};
    static const uint8_t repeat5_raw[] = {0xff, 0xff, 0xff, 0xff, 0xff};
    check("重复码 5 字节", decode_matches(repeat5_codes, sizeof(repeat5_codes), repeat5_raw, sizeof(repeat5_raw)));

    // 3 个不同字节：字面码 0x02 + 3 字节
    static const uint8_t literal3_codes[] = {0x02, 0x00, 0x11, 0x22};
    static const uint8_t literal3_raw[] = {0x00, 0x11, 0x22};
    check("字面码 3 字节", decode_matches(literal3_codes, sizeof(literal3_codes), literal3_raw, sizeof(literal3_raw)));

    // 2 个相同字节不够成重复码，编码器会写字面码
    static const uint8_t pair_codes[] = {0x01, 0xaa, 0xaa};
    static const uint8_t pair_raw[] = {0xaa, 0xaa};
    check("两字节走字面码", decode_matches(pair_codes, sizeof(pair_codes), pair_raw, sizeof(pair_raw)));

    // 重复码上限 130 字节
    static uint8_t run130_codes[] = {0xff, 0x55};
    static uint8_t run130_raw[130];
    memset(run130_raw, 0x55, sizeof(run130_raw));
    check("重复码 130 字节上限", decode_matches(run130_codes, sizeof(run130_codes), run130_raw, sizeof(run130_raw)));

    // 连写两个重复段：3x0xFF / 1x00 / 3x0xFF
    static const uint8_t mixed_codes[] = {0x80, 0xff, 0x00, 0x00, 0x80, 0xff};
    static const uint8_t mixed_raw[] = {0xff, 0xff, 0xff, 0x00, 0xff, 0xff, 0xff};
    check("重复+字面混合", decode_matches(mixed_codes, sizeof(mixed_codes), mixed_raw, sizeof(mixed_raw)));

    // 131 字节：130 的重复码 + 1 字面码
    static uint8_t run131_codes[] = {0xff, 0xff, 0x00, 0xff};
    static uint8_t run131_raw[131];
    memset(run131_raw, 0xff, sizeof(run131_raw));
    check("超上限拆两段", decode_matches(run131_codes, sizeof(run131_codes), run131_raw, sizeof(run131_raw)));

    // 半个码：只有控制字节，不消费
    static const uint8_t truncated_repeat[] = {0x82};
    check("重复码缺值不消费", decode_stops_partial(truncated_repeat, sizeof(truncated_repeat), sizeof(truncated_repeat),
                                                    0, 0));
    static const uint8_t truncated_literal[] = {0x02, 0x00, 0x11};
    check("字面码缺字不消费", decode_stops_partial(truncated_literal, sizeof(truncated_literal), 16, 0, 0));

    // 输出空间不够：整码放弃（固件据此回 BAD_BITMAP）
    static const uint8_t run10[] = {0x87, 0xee};
    check("输出空间不足整码放弃", decode_stops_partial(run10, sizeof(run10), 5, 0, 0));

    // 380B 首片只有 6 字节：网页上位机在 20B ATT 负载下的真实切分
    {
        uint8_t out[sizeof(text380_raw)];
        uint32_t offset = 0;
        uint32_t compressed = 0;
        size_t frames = sizeof(text380_chunk_len) / sizeof(text380_chunk_len[0]);
        int ok = 1;
        for (size_t i = 0; i < frames; i++) {
            uint32_t pos = 0;
            uint32_t len = EPD_RleDecompress(text380_chunks[i], text380_chunk_len[i], &pos, out + offset,
                                             (uint32_t)sizeof(out) - offset);
            if (pos != text380_chunk_len[i] || len != text380_decoded[i]) {
                printf("      帧 %zu 解压异常：pos=%u/%u len=%u/%u\n", i, pos, text380_chunk_len[i], len,
                       text380_decoded[i]);
                ok = 0;
                break;
            }
            offset += len;
            compressed += text380_chunk_len[i];
        }
        ok = ok && offset == sizeof(text380_raw) && memcmp(out, text380_raw, sizeof(text380_raw)) == 0;
        if (ok) printf("      %zu 帧拼回 %uB，压缩后共 %u 字节\n", frames, offset, compressed);
        check("380B 文字位图逐帧拼接（6B 帧）", ok);
    }

    // 同一张图按服务端 MTU 切片（单帧 91B）
    {
        uint8_t out[sizeof(text380_mtu_raw)];
        uint32_t offset = 0;
        size_t frames = sizeof(text380_mtu_chunk_len) / sizeof(text380_mtu_chunk_len[0]);
        int ok = 1;
        for (size_t i = 0; i < frames; i++) {
            uint32_t pos = 0;
            uint32_t len = EPD_RleDecompress(text380_mtu_chunks[i], text380_mtu_chunk_len[i], &pos, out + offset,
                                             (uint32_t)sizeof(out) - offset);
            if (pos != text380_mtu_chunk_len[i] || len != text380_mtu_decoded[i]) {
                ok = 0;
                break;
            }
            offset += len;
        }
        ok = ok && offset == sizeof(text380_mtu_raw) && memcmp(out, text380_mtu_raw, sizeof(text380_mtu_raw)) == 0;
        check("380B 文字位图逐帧拼接（244B 帧）", ok);
    }

    if (failures) {
        printf("\n%d 个用例失败\n", failures);
        return 1;
    }
    printf("\nall cases passed\n");
    return 0;
}

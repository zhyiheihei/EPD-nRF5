#ifndef __EPD_DASHBOARD_PROTOCOL_H__
#define __EPD_DASHBOARD_PROTOCOL_H__

#include <stdbool.h>
#include <stdint.h>

#define EPD_DASH_PROTOCOL_VERSION 0x01
#define EPD_DASH_MAX_SCHEDULES 3
#define EPD_DASH_MAX_FOODS 4
#define EPD_DASH_MAX_BITMAP_BYTES 1024

typedef enum {
    EPD_CMD_DASH_CAPS = 0x40,
    EPD_CMD_DASH_BEGIN = 0x41,
    EPD_CMD_DASH_BITMAP = 0x42,
    EPD_CMD_DASH_COMMIT = 0x43,
    EPD_CMD_DASH_ABORT = 0x44,
    EPD_CMD_DASH_SYNC_TIME = 0x45,
    EPD_CMD_DASH_STATUS = 0x46,
    EPD_NOTIFY_DASH_RESPONSE = 0xC0,
} epd_dashboard_command_t;

typedef enum {
    EPD_DASH_STATUS_OK = 0x00,
    EPD_DASH_STATUS_BAD_VERSION = 0x01,
    EPD_DASH_STATUS_BAD_LENGTH = 0x02,
    EPD_DASH_STATUS_BAD_STATE = 0x03,
    EPD_DASH_STATUS_BAD_TRANSACTION = 0x04,
    EPD_DASH_STATUS_BAD_SLOT = 0x05,
    EPD_DASH_STATUS_BAD_BITMAP = 0x06,
    EPD_DASH_STATUS_BAD_CRC = 0x07,
    EPD_DASH_STATUS_NO_MEMORY = 0x08,
    EPD_DASH_STATUS_BUSY = 0x09,
    EPD_DASH_STATUS_UNSUPPORTED = 0x0A,
    EPD_DASH_STATUS_TIMEOUT = 0x0B,
} epd_dashboard_status_t;

typedef enum {
    EPD_DASH_ASSET_SCHEDULE_0 = 0x00,
    EPD_DASH_ASSET_SCHEDULE_1 = 0x01,
    EPD_DASH_ASSET_SCHEDULE_2 = 0x02,
    EPD_DASH_ASSET_FOOD_0 = 0x10,
    EPD_DASH_ASSET_FOOD_1 = 0x11,
    EPD_DASH_ASSET_FOOD_2 = 0x12,
    EPD_DASH_ASSET_FOOD_3 = 0x13,
} epd_dashboard_asset_id_t;

enum {
    EPD_DASH_BITMAP_BEGIN = 0x01,
    EPD_DASH_BITMAP_END = 0x02,
    EPD_DASH_BITMAP_INVERT = 0x04,
    // payload 是 RLE 码流：解压后大小才算 offset/received 的增量，CRC 仍按解压后字节算
    EPD_DASH_BITMAP_RLE = 0x08,
};

enum {
    EPD_DASH_FEATURE_METADATA = 1u << 0,
    EPD_DASH_FEATURE_BITMAPS = 1u << 1,
    EPD_DASH_FEATURE_CRC16 = 1u << 2,
    EPD_DASH_FEATURE_TRANSACTION = 1u << 3,
    EPD_DASH_FEATURE_LOCAL_ICONS = 1u << 4,
    EPD_DASH_FEATURE_SYNC_TIME = 1u << 5,
    EPD_DASH_FEATURE_PARTIAL_REFRESH = 1u << 6,
    EPD_DASH_FEATURE_RLE = 1u << 7,
};

enum {
    EPD_DASH_COMMIT_REFRESH = 0x01,
    EPD_DASH_COMMIT_SLEEP = 0x02,
    EPD_DASH_COMMIT_PARTIAL = 0x04,
};

/** 局部刷新只有在面板已有一帧完整内容时才有效。
 *  上电/复位/OTA 后控制器里没有基准帧，局部刷新只按窗口重画，
 *  结果是把窗口驱动成一片黑——这时必须退回整屏刷新。 */
static inline bool epd_dash_want_partial(uint8_t commit_flags, bool panel_has_baseline) {
    return (commit_flags & EPD_DASH_COMMIT_PARTIAL) != 0 && panel_has_baseline;
}

#endif

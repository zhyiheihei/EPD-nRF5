#ifndef __GUI_H
#define __GUI_H

#include "Adafruit_GFX.h"

typedef enum {
    MODE_PICTURE = 0,
    MODE_CALENDAR = 1,
    MODE_CLOCK = 2,
} display_mode_t;

#define GUI_MAX_SCHEDULES 3
#define GUI_MAX_FOODS 4

// 看板右侧两栏的几何：绘制与位图叠加位置（EPD_service.c 的 dash_asset_position）
// 共用这里的常量，改布局只改这一处。位图尺寸由上位机侧写定（日程标题 320x20，
// 食品名 152x20），所以行高不能小于 GUI_DASH_BITMAP_H。
#define GUI_DASH_DIVIDER_X 424
#define GUI_DASH_PANEL_X 430
#define GUI_DASH_PANEL_WIDTH 360
#define GUI_DASH_PANEL_GAP 8          // 两栏之间的空隙
#define GUI_DASH_TITLE_H 34          // 面板标题栏（含下分隔线）
#define GUI_DASH_SCHEDULE_Y 10
#define GUI_DASH_SCHEDULE_H 182
#define GUI_DASH_FOOD_Y (GUI_DASH_SCHEDULE_Y + GUI_DASH_SCHEDULE_H + GUI_DASH_PANEL_GAP)
#define GUI_DASH_FOOD_H 270          // 底边留 10
#define GUI_DASH_TEXT_TOP 5          // 行内首行文字上沿
#define GUI_DASH_TEXT_H 15           // wqy12 屏幕文字行高（ascent+descent）
#define GUI_DASH_TITLE_GAP 4         // 时间行与标题位图之间的间隙
#define GUI_DASH_BITMAP_H 20         // 上位机位图行高（152x20 / 320x20）

// 局部刷新窗口：只覆盖食品面板的内容区（避开顶部红色标题线），
// 左边界多留 6px 把分隔线右侧一起刷掉，右边界贴到面板外框
#define GUI_DASH_PARTIAL_X (GUI_DASH_PANEL_X - 6)
#define GUI_DASH_PARTIAL_Y (GUI_DASH_FOOD_Y + GUI_DASH_TITLE_H)
#define GUI_DASH_PARTIAL_W (GUI_DASH_PANEL_WIDTH + 12)
#define GUI_DASH_PARTIAL_H (GUI_DASH_FOOD_H - GUI_DASH_TITLE_H)

typedef enum {
    FOOD_TYPE_FOOD = 0,
    FOOD_TYPE_DRINK = 1,
} gui_food_type_t;

typedef struct {
    uint32_t start_time;
    // 结束时间：跨天日程要显示「几号 时:分 - 几号 时:分」
    uint32_t end_time;
    char title[32];
} gui_schedule_t;

typedef struct {
    uint32_t expires_at;
    char name[20];
    gui_food_type_t type;
} gui_food_t;

typedef struct {
    display_mode_t mode;
    uint16_t color;
    uint16_t width;
    uint16_t height;
    uint32_t timestamp;
    uint8_t week_start;  // 0: Sunday, 1: Monday
    int8_t temperature;
    uint16_t voltage;
    char ssid[20];
    uint8_t schedule_count;
    gui_schedule_t schedules[GUI_MAX_SCHEDULES];
    uint8_t food_count;
    gui_food_t foods[GUI_MAX_FOODS];
} gui_data_t;

void DrawGUI(gui_data_t* data, buffer_callback callback, void* callback_data);

// 日程行时间文本（跨天显示起止，当天只显示开始）；返回静态缓冲
const char* GUI_FormatScheduleLine(uint32_t start_time, uint32_t end_time);

// 看板位图叠加位置（上位机按这两个坐标贴字，单位像素）
int16_t GUI_DashboardScheduleTitleX(void);
int16_t GUI_DashboardScheduleTitleY(uint8_t row);
int16_t GUI_DashboardFoodNameX(void);
int16_t GUI_DashboardFoodNameY(uint8_t row);

#endif

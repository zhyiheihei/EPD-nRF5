// 看板右侧两栏的几何单测：日程 3 行、食品 4 行在 800x480 下必须放得下，
// 且上位机贴的四组位图（日程标题 320x20、食品名 152x20）不能越界、不能压行。
// 布局常量集中在 GUI.h，绘制与贴图位置都按它算，这里只验证不变量。
// 跑法：make -f Makefile.test test
#include <stdio.h>

#include "GUI.h"
#include "EPD_dashboard_protocol.h"

// 上位机侧的位图尺寸（EPD-Dashboard/server/epd_food_server/protocol.py）
#define SCHEDULE_BITMAP_W 320
#define SCHEDULE_BITMAP_H 20
#define FOOD_BITMAP_W 152
#define FOOD_BITMAP_H 20

#define SCREEN_W 800
#define SCREEN_H 480
#define PANEL_RIGHT (GUI_DASH_PANEL_X + GUI_DASH_PANEL_WIDTH)
#define PANEL_BOTTOM_MARGIN 10

static int failures;

static void check(const char* name, int ok, int value) {
    if (!ok) failures++;
    printf("%s %-46s %d\n", ok ? "ok  " : "FAIL", name, value);
}

int main(void) {
    printf("布局：面板 x=%d w=%d，日程 y=%d h=%d，食品 y=%d h=%d\n", GUI_DASH_PANEL_X, GUI_DASH_PANEL_WIDTH,
           GUI_DASH_SCHEDULE_Y, GUI_DASH_SCHEDULE_H, GUI_DASH_FOOD_Y, GUI_DASH_FOOD_H);

    check("日程行数与协议上限一致", GUI_MAX_SCHEDULES == EPD_DASH_MAX_SCHEDULES, GUI_MAX_SCHEDULES);
    check("食品行数与协议上限一致", GUI_MAX_FOODS == EPD_DASH_MAX_FOODS, GUI_MAX_FOODS);

    // 两栏都在右侧区域内、上下不重叠
    check("分隔线在面板左侧", GUI_DASH_DIVIDER_X < GUI_DASH_PANEL_X, GUI_DASH_DIVIDER_X);
    check("面板右边不越界", PANEL_RIGHT <= SCREEN_W - 10, PANEL_RIGHT);
    check("日程栏在食品栏上方", GUI_DASH_SCHEDULE_Y + GUI_DASH_SCHEDULE_H < GUI_DASH_FOOD_Y,
          GUI_DASH_SCHEDULE_Y + GUI_DASH_SCHEDULE_H);
    check("食品栏底边留边距", GUI_DASH_FOOD_Y + GUI_DASH_FOOD_H <= SCREEN_H - PANEL_BOTTOM_MARGIN,
          GUI_DASH_FOOD_Y + GUI_DASH_FOOD_H);

    // 日程：标题位图叠在时间行下面，整行必须在面板内
    const int schedule_row_h = (GUI_DASH_SCHEDULE_H - GUI_DASH_TITLE_H) / GUI_MAX_SCHEDULES;
    const int schedule_block_h = GUI_DASH_TEXT_TOP + GUI_DASH_TEXT_H + GUI_DASH_TITLE_GAP + SCHEDULE_BITMAP_H;
    check("日程行高容得下时间行+标题位图", schedule_row_h >= schedule_block_h, schedule_row_h);
    check("日程标题位图高度与协议一致", GUI_DASH_BITMAP_H == SCHEDULE_BITMAP_H, GUI_DASH_BITMAP_H);
    check("日程标题位图右边不越界", GUI_DashboardScheduleTitleX() + SCHEDULE_BITMAP_W <= PANEL_RIGHT - 2,
          GUI_DashboardScheduleTitleX() + SCHEDULE_BITMAP_W);

    for (int row = 0; row < GUI_MAX_SCHEDULES; row++) {
        int top = GUI_DashboardScheduleTitleY(row);
        int bottom = top + SCHEDULE_BITMAP_H;
        char name[64];
        snprintf(name, sizeof(name), "日程标题 %d 位图落在面板内", row);
        check(name, top >= GUI_DASH_SCHEDULE_Y + GUI_DASH_TITLE_H && bottom <= GUI_DASH_SCHEDULE_Y + GUI_DASH_SCHEDULE_H - 4,
              top);
        if (row + 1 < GUI_MAX_SCHEDULES) {
            snprintf(name, sizeof(name), "日程标题 %d 不与下一行重叠", row);
            check(name, bottom < GUI_DashboardScheduleTitleY(row + 1), bottom);
        }
    }

    // 食品：4 行等距，图标 30px、文字 20px 都要放得下
    const int food_row_h = (GUI_DASH_FOOD_H - GUI_DASH_TITLE_H) / GUI_MAX_FOODS;
    check("食品行高容得下位图行", food_row_h >= FOOD_BITMAP_H + 4, food_row_h);
    check("食品行高容得下图标", food_row_h >= 30 + 4, food_row_h);
    check("食品名位图右边不越界", GUI_DashboardFoodNameX() + FOOD_BITMAP_W <= PANEL_RIGHT - 8,
          GUI_DashboardFoodNameX() + FOOD_BITMAP_W);

    for (int row = 0; row < GUI_MAX_FOODS; row++) {
        int top = GUI_DashboardFoodNameY(row);
        int bottom = top + FOOD_BITMAP_H;
        char name[64];
        snprintf(name, sizeof(name), "食品名 %d 位图落在面板内", row);
        check(name, top >= GUI_DASH_FOOD_Y + GUI_DASH_TITLE_H && bottom <= GUI_DASH_FOOD_Y + GUI_DASH_FOOD_H - 4, top);
        if (row + 1 < GUI_MAX_FOODS) {
            snprintf(name, sizeof(name), "食品名 %d 不与下一行重叠", row);
            check(name, bottom < GUI_DashboardFoodNameY(row + 1), bottom);
        }
    }

    // 局部刷新窗口：只覆盖食品内容区，且必须整块落在屏幕内
    check("局部窗口左边界在分隔线旁", GUI_DASH_PARTIAL_X <= GUI_DASH_DIVIDER_X, GUI_DASH_PARTIAL_X);
    check("局部窗口右边不越界", GUI_DASH_PARTIAL_X + GUI_DASH_PARTIAL_W <= SCREEN_W,
          GUI_DASH_PARTIAL_X + GUI_DASH_PARTIAL_W);
    check("局部窗口从红色标题线下方开始", GUI_DASH_PARTIAL_Y > GUI_DASH_FOOD_Y + 33, GUI_DASH_PARTIAL_Y);
    check("局部窗口覆盖到最后一个食品行",
          GUI_DASH_PARTIAL_Y + GUI_DASH_PARTIAL_H >= GUI_DashboardFoodNameY(GUI_MAX_FOODS - 1) + FOOD_BITMAP_H,
          GUI_DASH_PARTIAL_Y + GUI_DASH_PARTIAL_H);
    check("局部窗口不超出食品面板", GUI_DASH_PARTIAL_Y + GUI_DASH_PARTIAL_H <= GUI_DASH_FOOD_Y + GUI_DASH_FOOD_H,
          GUI_DASH_PARTIAL_Y + GUI_DASH_PARTIAL_H);

    // 上电后没有基准帧时，局部刷新请求必须退回整屏刷新
    const uint8_t partial_commit = EPD_DASH_COMMIT_REFRESH | EPD_DASH_COMMIT_PARTIAL;
    check("无基准帧时局部请求转全刷", !epd_dash_want_partial(partial_commit, false), 0);
    check("有基准帧时局部请求生效", epd_dash_want_partial(partial_commit, true), 1);
    check("全刷请求不受基准帧影响", !epd_dash_want_partial(EPD_DASH_COMMIT_REFRESH, true), 0);

    if (failures) {
        printf("\n%d 个用例失败\n", failures);
        return 1;
    }
    printf("\nall cases passed\n");
    return 0;
}

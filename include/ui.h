#pragma once
#include "config.h"
#include <lvgl.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>

extern SPIClass tsSPI;
extern XPT2046_Touchscreen ts;

extern lv_color_t draw_buf[DRAW_BUF_SIZE];
extern uint8_t *canv_buf;

extern lv_obj_t *ui_Main;
extern lv_obj_t *ui_ClassProbabilities;
extern lv_obj_t *ui_ClassProbabilities_Xaxis;
extern lv_obj_t *ui_ClassProbabilities_Yaxis1;
extern lv_obj_t *ui_ClassProbabilities_Yaxis2;
extern lv_obj_t *ui_DrawBox;
extern lv_obj_t *ui_Prediction;
extern lv_obj_t *ui_PDValue;
extern lv_obj_t *ui_Probability;
extern lv_obj_t *ui_PBValue;
extern lv_obj_t *ui_Clean;
extern lv_obj_t *ui_Test;
extern lv_obj_t *ui_TestLabel;

extern lv_coord_t ui_ClassProbabilities_series[LABEL_SIZE];

LV_IMG_DECLARE(CLEAN_ICON);

void ui_init();
void main_screean_create();
static void draw_line_on_canvas(lv_obj_t *cv, int x0, int y0, int x1, int y1, uint8_t radius, uint8_t gray);
void canvas_event_cb(lv_event_t *e);
void clear_event_cb(lv_event_t *e);
void test_event_cb(lv_event_t *e);
void touchscreen_cb(lv_indev_t *indev, lv_indev_data_t *data);
void draw_brush(lv_obj_t *cv, int x0, int y0, uint8_t radius, uint8_t gray);
bool get_point_on_obj(lv_obj_t *obj, lv_point_t *out);
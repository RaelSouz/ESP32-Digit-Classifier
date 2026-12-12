#include "ui.h"
#include "model.h"
#include <Arduino.h>

SPIClass tsSPI = SPIClass(VSPI);
XPT2046_Touchscreen ts = XPT2046_Touchscreen(XPT2046_CS, XPT2046_IRQ);

lv_color_t draw_buf[DRAW_BUF_SIZE];
uint8_t *canv_buf;

lv_obj_t *ui_Main;
lv_obj_t *ui_ClassProbabilities;
lv_obj_t *ui_ClassProbabilities_Xaxis;
lv_obj_t *ui_ClassProbabilities_Yaxis1;
lv_obj_t *ui_ClassProbabilities_Yaxis2;
lv_obj_t *ui_DrawBox;
lv_obj_t *ui_Prediction;
lv_obj_t *ui_PDValue;
lv_obj_t *ui_Probability;
lv_obj_t *ui_PBValue;
lv_obj_t *ui_Clean;
lv_obj_t *ui_Test;
lv_obj_t *ui_TestLabel;

lv_coord_t ui_ClassProbabilities_series[LABEL_SIZE] = {0};

void ui_init()
{
  lv_init();

  String LVGL_Arduino = String("LVGL Library Version: ") + lv_version_major() + "." + lv_version_minor() + "." + lv_version_patch();
  Serial.println(LVGL_Arduino);

  tsSPI.begin(XPT2046_CLK, XPT2046_MISO, XPT2046_MOSI, XPT2046_CS);
  ts.begin(tsSPI);
  ts.setRotation(2);

  Serial.println("Touchscreen configurado.");

  lv_display_t *disp;
  disp = lv_tft_espi_create(SCREEN_WIDTH, SCREEN_HEIGHT, draw_buf, sizeof(draw_buf));
  lv_display_set_rotation(disp, LV_DISPLAY_ROTATION_270);

  lv_indev_t *indev = lv_indev_create();
  lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(indev, touchscreen_cb);

  Serial.println("Display configurado.");

  main_screean_create();
  lv_disp_load_scr(ui_Main);
  Serial.println("Tela principal carregada.");
}

void main_screean_create()
{
  // Main screen
  ui_Main = lv_obj_create(NULL);
  lv_obj_remove_flag(ui_Main, LV_OBJ_FLAG_SCROLLABLE);

  // Canva for draw
  ui_DrawBox = lv_canvas_create(ui_Main);

  // L8 = 1 byte/pixel (grayscale)
  canv_buf = (uint8_t *)malloc(CANVAS_WIDTH * CANVAS_HEIGHT * sizeof(uint8_t));
  if (!canv_buf)
  {
    Serial.println("Falha ao alocar canvas!");
  }
  else
  {
    lv_canvas_set_buffer(ui_DrawBox, canv_buf, CANVAS_WIDTH, CANVAS_HEIGHT, LV_COLOR_FORMAT_L8);
  }

  lv_obj_add_event_cb(ui_DrawBox, canvas_event_cb, LV_EVENT_ALL, NULL);
  lv_canvas_fill_bg(ui_DrawBox, lv_color_white(), LV_OPA_100);
  lv_obj_add_flag(ui_DrawBox, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_width(ui_DrawBox, CANVAS_WIDTH);
  lv_obj_set_height(ui_DrawBox, CANVAS_WIDTH);
  lv_obj_set_x(ui_DrawBox, 10);
  lv_obj_set_y(ui_DrawBox, 10);
  lv_obj_remove_flag(ui_DrawBox, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_radius(ui_DrawBox, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_border_color(ui_DrawBox, lv_color_hex(0x808080), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_border_opa(ui_DrawBox, 100, LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_border_width(ui_DrawBox, 1, LV_PART_MAIN | LV_STATE_DEFAULT);

  // Label para predição
  ui_Prediction = lv_label_create(ui_Main);
  lv_obj_set_width(ui_Prediction, 150);
  lv_obj_set_height(ui_Prediction, 65);
  lv_obj_set_x(ui_Prediction, 160);
  lv_obj_set_y(ui_Prediction, 10);
  lv_label_set_text(ui_Prediction, "Prediction:");

  ui_PDValue = lv_label_create(ui_Prediction);
  lv_label_set_text(ui_PDValue, "");
  lv_obj_set_width(ui_PDValue, LV_SIZE_CONTENT);
  lv_obj_set_height(ui_PDValue, LV_SIZE_CONTENT);
  lv_obj_set_x(ui_PDValue, 0);
  lv_obj_set_y(ui_PDValue, 10);
  lv_obj_set_align(ui_PDValue, LV_ALIGN_CENTER);
  lv_obj_set_style_text_color(ui_PDValue, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_text_opa(ui_PDValue, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_text_font(ui_PDValue, &lv_font_montserrat_48, LV_PART_MAIN | LV_STATE_DEFAULT);

  // Label para probabilidade
  ui_Probability = lv_label_create(ui_Main);
  lv_obj_set_width(ui_Probability, LV_SIZE_CONTENT);
  lv_obj_set_height(ui_Probability, LV_SIZE_CONTENT);
  lv_obj_set_x(ui_Probability, 160);
  lv_obj_set_y(ui_Probability, 85);
  lv_label_set_text(ui_Probability, "Probability:");

  ui_PBValue = lv_label_create(ui_Probability);
  lv_label_set_text(ui_PBValue, "");
  lv_obj_set_width(ui_PBValue, LV_SIZE_CONTENT);
  lv_obj_set_height(ui_PBValue, LV_SIZE_CONTENT);
  lv_obj_set_x(ui_PBValue, 90);
  lv_obj_set_y(ui_PBValue, 0);

  // Botão para limpar o canvas
  ui_Clean = lv_button_create(ui_Main);
  lv_obj_add_event_cb(ui_Clean, clear_event_cb, LV_EVENT_ALL, NULL);
  lv_obj_set_width(ui_Clean, 40);
  lv_obj_set_height(ui_Clean, 32);
  lv_obj_set_x(ui_Clean, 160);
  lv_obj_set_y(ui_Clean, 115);
  lv_obj_add_flag(ui_Clean, LV_OBJ_FLAG_SCROLL_ON_FOCUS);
  lv_obj_remove_flag(ui_Clean, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_bg_image_src(ui_Clean, &clean_icon, LV_PART_MAIN | LV_STATE_DEFAULT);

  // Botão para teste de inferência
  ui_Test = lv_button_create(ui_Main);
  lv_obj_add_event_cb(ui_Test, test_event_cb, LV_EVENT_ALL, NULL);
  lv_obj_set_width(ui_Test, 100);
  lv_obj_set_height(ui_Test, 32);
  lv_obj_set_x(ui_Test, 210);
  lv_obj_set_y(ui_Test, 115);
  lv_obj_add_flag(ui_Test, LV_OBJ_FLAG_SCROLL_ON_FOCUS);
  lv_obj_remove_flag(ui_Test, LV_OBJ_FLAG_SCROLLABLE);

  ui_TestLabel = lv_label_create(ui_Test);
  lv_obj_set_width(ui_TestLabel, LV_SIZE_CONTENT);
  lv_obj_set_height(ui_TestLabel, LV_SIZE_CONTENT);
  lv_obj_set_align(ui_TestLabel, LV_ALIGN_CENTER);
  lv_label_set_text(ui_TestLabel, "Test");
  lv_obj_set_style_text_color(ui_TestLabel, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_text_opa(ui_TestLabel, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_text_align(ui_TestLabel, LV_TEXT_ALIGN_AUTO, LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_text_decor(ui_TestLabel, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_text_font(ui_TestLabel, &lv_font_montserrat_16, LV_PART_MAIN | LV_STATE_DEFAULT);

  // Grafico de probabilidades
  ui_ClassProbabilities = lv_chart_create(ui_Main);
  lv_obj_set_width(ui_ClassProbabilities, 300);
  lv_obj_set_height(ui_ClassProbabilities, 57);
  lv_obj_set_x(ui_ClassProbabilities, 10);
  lv_obj_set_y(ui_ClassProbabilities, 160);
  lv_obj_add_flag(ui_ClassProbabilities, LV_OBJ_FLAG_OVERFLOW_VISIBLE);
  lv_obj_remove_flag(ui_ClassProbabilities, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_flag(ui_ClassProbabilities, LV_OBJ_FLAG_OVERFLOW_VISIBLE);
  lv_chart_set_type(ui_ClassProbabilities, LV_CHART_TYPE_BAR);
  lv_chart_set_range(ui_ClassProbabilities, LV_CHART_AXIS_PRIMARY_Y, 0, 0);
  lv_chart_set_div_line_count(ui_ClassProbabilities, 5, 5);
  lv_obj_set_style_radius(ui_ClassProbabilities, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_border_color(ui_ClassProbabilities, lv_color_hex(0x808080), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_border_opa(ui_ClassProbabilities, 100, LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_border_width(ui_ClassProbabilities, 1, LV_PART_MAIN | LV_STATE_DEFAULT);

  ui_ClassProbabilities_Xaxis = lv_scale_create(ui_ClassProbabilities);
  lv_scale_set_mode(ui_ClassProbabilities_Xaxis, LV_SCALE_MODE_HORIZONTAL_BOTTOM);
  lv_obj_set_size(ui_ClassProbabilities_Xaxis, lv_pct(100), 50);
  lv_obj_set_align(ui_ClassProbabilities_Xaxis, LV_ALIGN_BOTTOM_MID);
  lv_obj_set_y(ui_ClassProbabilities_Xaxis, 50 + lv_obj_get_style_pad_bottom(ui_ClassProbabilities, LV_PART_MAIN) + lv_obj_get_style_border_width(ui_ClassProbabilities, LV_PART_MAIN));
  lv_obj_set_style_line_width(ui_ClassProbabilities_Xaxis, 0, LV_PART_MAIN);
  lv_obj_set_style_line_width(ui_ClassProbabilities_Xaxis, 1, LV_PART_ITEMS);
  lv_obj_set_style_line_width(ui_ClassProbabilities_Xaxis, 1, LV_PART_INDICATOR);
  lv_obj_set_style_length(ui_ClassProbabilities_Xaxis, 5, LV_PART_ITEMS);
  lv_obj_set_style_length(ui_ClassProbabilities_Xaxis, 2, LV_PART_INDICATOR);
  lv_scale_set_range(ui_ClassProbabilities_Xaxis, 0, 10 > 0 ? 10 - 1 : 0);
  lv_scale_set_total_tick_count(ui_ClassProbabilities_Xaxis, (10 > 0 ? 10 - 1 : 0) * 1 + 1);
  lv_scale_set_major_tick_every(ui_ClassProbabilities_Xaxis, 1 >= 1 ? 1 : 1);
  ui_ClassProbabilities_Yaxis1 = lv_scale_create(ui_ClassProbabilities);
  lv_scale_set_mode(ui_ClassProbabilities_Yaxis1, LV_SCALE_MODE_VERTICAL_LEFT);
  lv_obj_set_size(ui_ClassProbabilities_Yaxis1, 50, lv_pct(100));
  lv_obj_set_align(ui_ClassProbabilities_Yaxis1, LV_ALIGN_LEFT_MID);
  lv_obj_set_x(
      ui_ClassProbabilities_Yaxis1, -50 - lv_obj_get_style_pad_left(ui_ClassProbabilities, LV_PART_MAIN) - lv_obj_get_style_border_width(ui_ClassProbabilities, LV_PART_MAIN) + 2);
  lv_obj_set_style_line_width(ui_ClassProbabilities_Yaxis1, 0, LV_PART_MAIN);
  lv_obj_set_style_line_width(ui_ClassProbabilities_Yaxis1, 1, LV_PART_ITEMS);
  lv_obj_set_style_line_width(ui_ClassProbabilities_Yaxis1, 1, LV_PART_INDICATOR);
  lv_obj_set_style_length(ui_ClassProbabilities_Yaxis1, 0, LV_PART_ITEMS);
  lv_obj_set_style_length(ui_ClassProbabilities_Yaxis1, 0, LV_PART_INDICATOR);
  lv_scale_set_range(ui_ClassProbabilities_Yaxis1, 0, 0);
  lv_scale_set_total_tick_count(ui_ClassProbabilities_Yaxis1, (0 > 0 ? 0 - 1 : 0) * 0 + 1);
  lv_scale_set_major_tick_every(ui_ClassProbabilities_Yaxis1, 0 >= 1 ? 0 : 1);
  lv_scale_set_label_show(ui_ClassProbabilities_Yaxis1, false);
  ui_ClassProbabilities_Yaxis2 = lv_scale_create(ui_ClassProbabilities);
  lv_scale_set_mode(ui_ClassProbabilities_Yaxis2, LV_SCALE_MODE_VERTICAL_RIGHT);
  lv_obj_set_size(ui_ClassProbabilities_Yaxis2, 25, lv_pct(100));
  lv_obj_set_align(ui_ClassProbabilities_Yaxis2, LV_ALIGN_RIGHT_MID);
  lv_obj_set_x(ui_ClassProbabilities_Yaxis2, 25 + lv_obj_get_style_pad_right(ui_ClassProbabilities, LV_PART_MAIN) + lv_obj_get_style_border_width(ui_ClassProbabilities, LV_PART_MAIN) + 1);
  lv_obj_set_style_line_width(ui_ClassProbabilities_Yaxis2, 0, LV_PART_MAIN);
  lv_obj_set_style_line_width(ui_ClassProbabilities_Yaxis2, 1, LV_PART_ITEMS);
  lv_obj_set_style_line_width(ui_ClassProbabilities_Yaxis2, 1, LV_PART_INDICATOR);
  lv_obj_set_style_length(ui_ClassProbabilities_Yaxis2, 0, LV_PART_ITEMS);
  lv_obj_set_style_length(ui_ClassProbabilities_Yaxis2, 0, LV_PART_INDICATOR);
  lv_scale_set_total_tick_count(ui_ClassProbabilities_Yaxis2, (0 > 0 ? 0 - 1 : 0) * 0 + 1);
  lv_scale_set_major_tick_every(ui_ClassProbabilities_Yaxis2, 0 >= 1 ? 0 : 1);
  lv_scale_set_label_show(ui_ClassProbabilities_Yaxis2, false);
  lv_chart_series_t *ui_ClassProbabilities_series_1 = lv_chart_add_series(ui_ClassProbabilities, lv_color_hex(0x56AAFF), LV_CHART_AXIS_SECONDARY_Y);
  lv_chart_set_ext_y_array(ui_ClassProbabilities, ui_ClassProbabilities_series_1, ui_ClassProbabilities_series);

  lv_obj_set_style_text_color(ui_ClassProbabilities_Xaxis, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_text_opa(ui_ClassProbabilities_Xaxis, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_text_color(ui_ClassProbabilities_Yaxis1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_text_opa(ui_ClassProbabilities_Yaxis1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_text_color(ui_ClassProbabilities_Yaxis2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_text_opa(ui_ClassProbabilities_Yaxis2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_text_font(ui_ClassProbabilities_Xaxis, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_text_font(ui_ClassProbabilities_Yaxis1, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_text_font(ui_ClassProbabilities_Yaxis2, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_outline_pad(ui_ClassProbabilities, LV_MAX3(50, 50, 25), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_outline_width(ui_ClassProbabilities, -1, LV_PART_MAIN | LV_STATE_DEFAULT);

  Serial.println("Tela principal criada.");
}

static void draw_line_on_canvas(lv_obj_t *cv, int x0, int y0, int x1, int y1, uint8_t radius, uint8_t gray)
{
    int dx = abs(x1 - x0);
    int dy = -abs(y1 - y0);
    int sx = x0 < x1 ? 1 : -1;
    int sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;

    uint8_t *buf = (uint8_t *)lv_canvas_get_buf(cv);
    int w = CANVAS_WIDTH;
    int h = CANVAS_HEIGHT;
    int r2 = radius * radius;

    while (true) {
        for (int py = -radius; py <= radius; py++) {
            int y = y0 + py;
            if (y < 0 || y >= h) continue;
            for (int px = -radius; px <= radius; px++) {
                int x = x0 + px;
                if (x < 0 || x >= w) continue;
                int dist2 = px * px + py * py;
                if (dist2 > r2) continue;
                float factor = 1.0f - (float)dist2 / r2;
                if (factor < 0) factor = 0;
                if (factor > 1) factor = 1;
                uint8_t opa = (uint8_t)(factor * 255);
                uint8_t current = buf[y * w + x];
                uint16_t blended = (current * (255 - opa) + gray * opa) >> 8;
                buf[y * w + x] = (uint8_t)blended;
            }
        }

        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
    lv_obj_invalidate(cv);
}

void canvas_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_point_t p;

    static int prev_x = -1, prev_y = -1;
    static bool has_prev = false;

    if (code == LV_EVENT_PRESSED) {
        if (get_point_on_obj(ui_DrawBox, &p)) {
            prev_x = p.x;
            prev_y = p.y;
            has_prev = true;
            draw_brush(ui_DrawBox, p.x, p.y, 4, 100);
        }
    }
    else if (code == LV_EVENT_PRESSING) {
        if (get_point_on_obj(ui_DrawBox, &p)) {
            if (has_prev) {
                draw_line_on_canvas(ui_DrawBox, prev_x, prev_y, p.x, p.y, 4, 100);
            }
            prev_x = p.x;
            prev_y = p.y;
            has_prev = true;
        }
    }
    else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
        has_prev = false;
        prev_x = prev_y = -1;
    }
}

void clear_event_cb(lv_event_t *e)
{
  if (lv_event_get_code(e) == LV_EVENT_CLICKED)
  {
    lv_canvas_fill_bg(ui_DrawBox, lv_color_white(), LV_OPA_100);

    lv_label_set_text(ui_PDValue, "");
    lv_label_set_text(ui_PBValue, "");

    for (int i = 0; i < LABEL_SIZE; i++)
      ui_ClassProbabilities_series[i] = 0;
    lv_obj_invalidate(ui_ClassProbabilities);
  }
}

void test_event_cb(lv_event_t *e)
{
  if (lv_event_get_code(e) == LV_EVENT_CLICKED)
  {
    String pd, pb;
    int8 pvec[LABEL_SIZE];
    inference(canv_buf, pd, pb, pvec);

    lv_label_set_text(ui_PDValue, pd.c_str());
    lv_label_set_text(ui_PBValue, pb.c_str());

    for (int i = 0; i < LABEL_SIZE; i++)
      ui_ClassProbabilities_series[i] = pvec[i];
    lv_obj_invalidate(ui_ClassProbabilities);
  }
}

void touchscreen_cb(lv_indev_t *indev, lv_indev_data_t *data)
{
  if (ts.tirqTouched() && ts.touched())
  {
    TS_Point p = ts.getPoint();
    int x = map(p.x, 314, 3874, 1, SCREEN_WIDTH);
    int y = map(p.y, 307, 3957, 1, SCREEN_HEIGHT);

    data->state = LV_INDEV_STATE_PRESSED;

    data->point.x = x;
    data->point.y = y;
  }
  else
  {
    data->state = LV_INDEV_STATE_RELEASED;
  }
}

void draw_brush(lv_obj_t *cv, int x0, int y0, uint8_t radius, uint8_t gray)
{
  int r2 = radius * radius;

  for (int dy = -radius; dy <= radius; dy++)
  {
    for (int dx = -radius; dx <= radius; dx++)
    {
      int x = x0 + dx;
      int y = y0 + dy;

      if (x < 0 || y < 0 || x >= CANVAS_WIDTH || y >= CANVAS_HEIGHT)
        continue;

      int dist2 = dx * dx + dy * dy;
      if (dist2 > r2)
        continue;

      // Simple Antialiasing
      float factor = 1.0f - ((float)dist2 / r2);
      if (factor < 0)
        factor = 0;
      if (factor > 1)
        factor = 1;

      uint8_t opa = (uint8_t)(factor * 255);

      // Escrita no buffer L8
      uint8_t *buf = (uint8_t *)lv_canvas_get_buf(cv);
      uint8_t current = buf[y * CANVAS_WIDTH + x];
      // Blend: new = current * (1-opa/255) + gray * (opa/255)
      uint16_t blended = (current * (255 - opa) + gray * opa) >> 8;
      buf[y * CANVAS_WIDTH + x] = (uint8_t)blended;
    }
  }
  lv_obj_invalidate(cv);
}

bool get_point_on_obj(lv_obj_t *obj, lv_point_t *out)
{
  lv_indev_t *indev = lv_indev_active();
  if (!indev)
    return false;
  lv_point_t p;
  lv_indev_get_point(indev, &p);
  lv_area_t a;
  lv_obj_get_coords(obj, &a);
  out->x = p.x - a.x1;
  out->y = p.y - a.y1;
  return true;
}
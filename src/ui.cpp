#include "ui.h"
#include "model.h"
#include <Arduino.h>

SPIClass tsSPI = SPIClass(VSPI);
XPT2046_Touchscreen ts = XPT2046_Touchscreen(XPT2046_CS, XPT2046_IRQ);

lv_color_t draw_buf[DRAW_BUF_SIZE];
uint8_t *canv_buf;

lv_obj_t *ui_Main;
lv_obj_t *ui_DrawBox;
lv_obj_t *ui_Clean;
lv_obj_t *ui_Classify;
lv_obj_t *ui_Panel;
lv_obj_t *ui_DigitLabel;
lv_obj_t *ui_ConfLabel;
lv_obj_t *ui_ProbLabel;
lv_obj_t *ui_Top3Digit[3];
lv_obj_t *ui_Top3Bar[3];
lv_obj_t *ui_Top3Pct[3];
lv_obj_t *ui_InferenceLabel;
lv_obj_t *ui_TimeDot;
lv_obj_t *ui_TimeLabel;
lv_obj_t *ui_CanvasHint;

// Top 3 bars inside panel
const lv_color_t bar_colors[3] = {
  lv_color_hex(ui_theme::BAR[0]),
  lv_color_hex(ui_theme::BAR[1]),
  lv_color_hex(ui_theme::BAR[2])
};
const lv_color_t bar_text_colors[3] = {
  lv_color_hex(ui_theme::TOP3_TEXT[0]),
  lv_color_hex(ui_theme::TOP3_TEXT[1]),
  lv_color_hex(ui_theme::TOP3_TEXT[2])
};

void ui_init()
{
  lv_init();

  String LVGL_Arduino = String("LVGL Library Version: ") + lv_version_major() + "." + lv_version_minor() + "." + lv_version_patch();
  Serial.println(LVGL_Arduino);

  tsSPI.begin(XPT2046_CLK, XPT2046_MISO, XPT2046_MOSI, XPT2046_CS);
  ts.begin(tsSPI);
  ts.setRotation(2);

  Serial.println("Touchscreen configured.");

  lv_display_t *disp;
  disp = lv_tft_espi_create(SCREEN_WIDTH, SCREEN_HEIGHT, draw_buf, sizeof(draw_buf));
  lv_display_set_rotation(disp, LV_DISPLAY_ROTATION_270);

  lv_indev_t *indev = lv_indev_create();
  lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(indev, touchscreen_cb);

  Serial.println("Display configured.");

  main_screean_create();
  lv_disp_load_scr(ui_Main);
  Serial.println("Main screen loaded.");
}

void main_screean_create()
{
  // Main screen
  ui_Main = lv_obj_create(NULL);
  lv_obj_remove_flag(ui_Main, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_bg_color(ui_Main, lv_color_hex(ui_theme::BG), LV_PART_MAIN | LV_STATE_DEFAULT);

  // Canvas for drawing
  ui_DrawBox = lv_canvas_create(ui_Main);

  canv_buf = (uint8_t *)malloc(CANVAS_WIDTH * CANVAS_HEIGHT * sizeof(uint8_t));
  if (!canv_buf)
  {
    Serial.println("Failed to allocate canvas!");
  }
  else
  {
    lv_canvas_set_buffer(ui_DrawBox, canv_buf, CANVAS_WIDTH, CANVAS_HEIGHT, LV_COLOR_FORMAT_L8);
  }

  lv_obj_add_event_cb(ui_DrawBox, canvas_event_cb, LV_EVENT_ALL, NULL);
  lv_canvas_fill_bg(ui_DrawBox, lv_color_hex(ui_theme::SURFACE), LV_OPA_100);
  lv_obj_add_flag(ui_DrawBox, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_width(ui_DrawBox, CANVAS_WIDTH);
  lv_obj_set_height(ui_DrawBox, CANVAS_HEIGHT);
  lv_obj_set_x(ui_DrawBox, ui_theme::CANVAS_X);
  lv_obj_set_y(ui_DrawBox, ui_theme::CANVAS_Y);
  lv_obj_remove_flag(ui_DrawBox, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_radius(ui_DrawBox, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_border_color(ui_DrawBox, lv_color_hex(ui_theme::BORDER_CANVAS), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_border_opa(ui_DrawBox, 100, LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_border_width(ui_DrawBox, 1, LV_PART_MAIN | LV_STATE_DEFAULT);

  // Clear button
  ui_Clean = lv_button_create(ui_Main);
  lv_obj_add_event_cb(ui_Clean, clean_event_cb, LV_EVENT_ALL, NULL);
  lv_obj_set_width(ui_Clean, ui_theme::CLEAN_W);
  lv_obj_set_height(ui_Clean, ui_theme::CLEAN_H);
  lv_obj_set_x(ui_Clean, ui_theme::CLEAN_X);
  lv_obj_set_y(ui_Clean, ui_theme::CLEAN_Y);
  lv_obj_remove_flag(ui_Clean, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_bg_color(ui_Clean, lv_color_hex(ui_theme::ACCENT), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_radius(ui_Clean, ui_theme::CLEAN_R, LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_bg_image_src(ui_Clean, &clean_icon, LV_PART_MAIN | LV_STATE_DEFAULT);

  // Classify button
  ui_Classify = lv_button_create(ui_Main);
  lv_obj_add_event_cb(ui_Classify, classify_event_cb, LV_EVENT_ALL, NULL);
  lv_obj_set_width(ui_Classify, ui_theme::CLASSIFY_W);
  lv_obj_set_height(ui_Classify, ui_theme::CLASSIFY_H);
  lv_obj_set_x(ui_Classify, ui_theme::CLASSIFY_X);
  lv_obj_set_y(ui_Classify, ui_theme::CLASSIFY_Y);
  lv_obj_remove_flag(ui_Classify, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_bg_color(ui_Classify, lv_color_hex(ui_theme::ACCENT), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_radius(ui_Classify, ui_theme::CLASSIFY_R, LV_PART_MAIN | LV_STATE_DEFAULT);

  lv_obj_t *classify_label = lv_label_create(ui_Classify);
  lv_label_set_text(classify_label, "Classify");
  lv_obj_set_width(classify_label, LV_SIZE_CONTENT);
  lv_obj_set_height(classify_label, LV_SIZE_CONTENT);
  lv_obj_set_align(classify_label, LV_ALIGN_CENTER);
  lv_obj_set_style_text_color(classify_label, lv_color_hex(ui_theme::ON_ACCENT), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_text_font(classify_label, &lv_font_montserrat_18, LV_PART_MAIN | LV_STATE_DEFAULT);

  // Prediction panel
  ui_Panel = lv_obj_create(ui_Main);
  lv_obj_set_width(ui_Panel, ui_theme::PANEL_W);
  lv_obj_set_height(ui_Panel, ui_theme::PANEL_H);
  lv_obj_set_x(ui_Panel, ui_theme::PANEL_X);
  lv_obj_set_y(ui_Panel, ui_theme::PANEL_Y);
  lv_obj_remove_flag(ui_Panel, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_bg_color(ui_Panel, lv_color_hex(ui_theme::SURFACE), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_border_color(ui_Panel, lv_color_hex(ui_theme::BORDER), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_border_opa(ui_Panel, 100, LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_border_width(ui_Panel, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_radius(ui_Panel, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_pad_all(ui_Panel, 8, LV_PART_MAIN | LV_STATE_DEFAULT);

  // Digit: y=0, 44px (48 available), center, #212121
  ui_DigitLabel = lv_label_create(ui_Panel);
  lv_label_set_text(ui_DigitLabel, "-");
  lv_obj_set_width(ui_DigitLabel, LV_SIZE_CONTENT);
  lv_obj_set_height(ui_DigitLabel, LV_SIZE_CONTENT);
  lv_obj_set_align(ui_DigitLabel, LV_ALIGN_TOP_MID);
  lv_obj_set_x(ui_DigitLabel, 0);
  lv_obj_set_y(ui_DigitLabel, 0);
  lv_obj_set_style_text_color(ui_DigitLabel, lv_color_hex(ui_theme::TEXT), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_text_font(ui_DigitLabel, &lv_font_montserrat_44, LV_PART_MAIN | LV_STATE_DEFAULT);

  // Confidence title: y=50, 12px, center, #616161
  ui_ConfLabel = lv_label_create(ui_Panel);
  lv_label_set_text(ui_ConfLabel, "Confidence");
  lv_obj_set_width(ui_ConfLabel, LV_SIZE_CONTENT);
  lv_obj_set_height(ui_ConfLabel, LV_SIZE_CONTENT);
  lv_obj_set_align(ui_ConfLabel, LV_ALIGN_TOP_MID);
  lv_obj_set_x(ui_ConfLabel, 0);
  lv_obj_set_y(ui_ConfLabel, 50);
  lv_obj_set_style_text_color(ui_ConfLabel, lv_color_hex(ui_theme::TEXT_MUTED), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_text_font(ui_ConfLabel, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);

  // Probability value: y=68, 22px (16 available), center, #212121
  ui_ProbLabel = lv_label_create(ui_Panel);
  lv_label_set_text(ui_ProbLabel, "--");
  lv_obj_set_width(ui_ProbLabel, LV_SIZE_CONTENT);
  lv_obj_set_height(ui_ProbLabel, LV_SIZE_CONTENT);
  lv_obj_set_align(ui_ProbLabel, LV_ALIGN_TOP_MID);
  lv_obj_set_x(ui_ProbLabel, 0);
  lv_obj_set_y(ui_ProbLabel, 68);
  lv_obj_set_style_text_color(ui_ProbLabel, lv_color_hex(ui_theme::TEXT), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_text_font(ui_ProbLabel, &lv_font_montserrat_16, LV_PART_MAIN | LV_STATE_DEFAULT);

  for (int i = 0; i < 3; i++)
  {
    int y = ui_theme::TOP3_Y0 + i * ui_theme::TOP3_STEP;

    // Digit label: x=0, width 14, left aligned
    ui_Top3Digit[i] = lv_label_create(ui_Panel);
    lv_label_set_text(ui_Top3Digit[i], "-");
    lv_obj_set_width(ui_Top3Digit[i], ui_theme::TOP3_DIGIT_W);
    lv_obj_set_height(ui_Top3Digit[i], LV_SIZE_CONTENT);
    lv_obj_set_align(ui_Top3Digit[i], LV_ALIGN_TOP_LEFT);
    lv_obj_set_x(ui_Top3Digit[i], 0);
    lv_obj_set_y(ui_Top3Digit[i], y);
    lv_obj_set_style_text_color(ui_Top3Digit[i], bar_text_colors[i], LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_Top3Digit[i], &lv_font_montserrat_16, LV_PART_MAIN | LV_STATE_DEFAULT);

    // Bar track: x=18, 44x10, radius 5, track ui_theme::TEXT
    ui_Top3Bar[i] = lv_bar_create(ui_Panel);
    lv_obj_set_width(ui_Top3Bar[i], ui_theme::TOP3_BAR_W);
    lv_obj_set_height(ui_Top3Bar[i], ui_theme::TOP3_BAR_H);
    lv_obj_set_align(ui_Top3Bar[i], LV_ALIGN_TOP_LEFT);
    lv_obj_set_x(ui_Top3Bar[i], ui_theme::TOP3_BAR_X);
    lv_obj_set_y(ui_Top3Bar[i], y + 1);
    lv_obj_set_style_bg_color(ui_Top3Bar[i], lv_color_hex(ui_theme::TRACK), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_Top3Bar[i], LV_OPA_COVER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui_Top3Bar[i], ui_theme::TOP3_BAR_R, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_Top3Bar[i], lv_color_hex(ui_theme::BAR[i]), LV_PART_INDICATOR | LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui_Top3Bar[i], ui_theme::TOP3_BAR_R, LV_PART_INDICATOR | LV_STATE_DEFAULT);
    lv_bar_set_range(ui_Top3Bar[i], 0, 100);
    lv_bar_set_value(ui_Top3Bar[i], 0, LV_ANIM_OFF);

    // Percentage: x=66, width 38, right aligned
    ui_Top3Pct[i] = lv_label_create(ui_Panel);
    lv_label_set_text(ui_Top3Pct[i], "--");
    lv_obj_set_width(ui_Top3Pct[i], ui_theme::TOP3_PCT_W);
    lv_obj_set_height(ui_Top3Pct[i], LV_SIZE_CONTENT);
    lv_obj_set_align(ui_Top3Pct[i], LV_ALIGN_TOP_LEFT);
    lv_obj_set_x(ui_Top3Pct[i], ui_theme::TOP3_PCT_X);
    lv_obj_set_y(ui_Top3Pct[i], y);
    lv_obj_set_style_text_align(ui_Top3Pct[i], LV_TEXT_ALIGN_RIGHT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui_Top3Pct[i], lv_color_hex(ui_theme::TOP3_TEXT[i]), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_Top3Pct[i], &lv_font_montserrat_16, LV_PART_MAIN | LV_STATE_DEFAULT);

    // Empty state: hide Top 3 until first classification
    lv_obj_add_flag(ui_Top3Digit[i], LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(ui_Top3Bar[i], LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(ui_Top3Pct[i], LV_OBJ_FLAG_HIDDEN);
  }

  // Inference title: y=168, 12px, left aligned, #616161
  ui_InferenceLabel = lv_label_create(ui_Panel);
  lv_label_set_text(ui_InferenceLabel, "Inference");
  lv_obj_set_width(ui_InferenceLabel, LV_SIZE_CONTENT);
  lv_obj_set_height(ui_InferenceLabel, LV_SIZE_CONTENT);
  lv_obj_set_align(ui_InferenceLabel, LV_ALIGN_TOP_LEFT);
  lv_obj_set_x(ui_InferenceLabel, 8);
  lv_obj_set_y(ui_InferenceLabel, 168);
  lv_obj_set_style_text_color(ui_InferenceLabel, lv_color_hex(ui_theme::TEXT_MUTED), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_text_font(ui_InferenceLabel, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);

  // Time dot: 7px circle, y=187, aligned with the 'ms' label
  ui_TimeDot = lv_obj_create(ui_Panel);
  lv_obj_set_width(ui_TimeDot, 7);
  lv_obj_set_height(ui_TimeDot, 7);
  lv_obj_set_align(ui_TimeDot, LV_ALIGN_TOP_LEFT);
  lv_obj_set_x(ui_TimeDot, 8);
  lv_obj_set_y(ui_TimeDot, 189);
  lv_obj_set_style_radius(ui_TimeDot, 7, LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_bg_color(ui_TimeDot, lv_color_hex(ui_theme::BORDER_CANVAS), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_bg_opa(ui_TimeDot, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_border_width(ui_TimeDot, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

  // Time label: "-- ms", 18px, y=182, #9E9E9E (empty state)
  ui_TimeLabel = lv_label_create(ui_Panel);
  lv_label_set_text(ui_TimeLabel, "-- ms");
  lv_obj_set_width(ui_TimeLabel, LV_SIZE_CONTENT);
  lv_obj_set_height(ui_TimeLabel, LV_SIZE_CONTENT);
  lv_obj_set_align(ui_TimeLabel, LV_ALIGN_TOP_LEFT);
  lv_obj_set_x(ui_TimeLabel, 18);
  lv_obj_set_y(ui_TimeLabel, 182);
  lv_obj_set_style_text_color(ui_TimeLabel, lv_color_hex(ui_theme::TEXT_EMPTY), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_text_font(ui_TimeLabel, &lv_font_montserrat_18, LV_PART_MAIN | LV_STATE_DEFAULT);

  // Empty canvas hint: "Draw a digit", 14px #6B6B6B, centered on canvas
  ui_CanvasHint = lv_label_create(ui_DrawBox);
  lv_label_set_text(ui_CanvasHint, "Draw a digit");
  lv_obj_set_width(ui_CanvasHint, LV_SIZE_CONTENT);
  lv_obj_set_height(ui_CanvasHint, LV_SIZE_CONTENT);
  lv_obj_set_align(ui_CanvasHint, LV_ALIGN_CENTER);
  lv_obj_set_style_text_color(ui_CanvasHint, lv_color_hex(ui_theme::TEXT_HINT), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_text_font(ui_CanvasHint, &lv_font_montserrat_14, LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_clear_flag(ui_CanvasHint, LV_OBJ_FLAG_CLICKABLE);

  // Empty state
  lv_label_set_text(ui_DigitLabel, "-");
  lv_obj_set_style_text_color(ui_DigitLabel, lv_color_hex(ui_theme::TEXT_EMPTY), LV_PART_MAIN | LV_STATE_DEFAULT);

  lv_label_set_text(ui_ProbLabel, "--");
  lv_obj_set_style_text_color(ui_ProbLabel, lv_color_hex(ui_theme::TEXT_EMPTY), LV_PART_MAIN | LV_STATE_DEFAULT);

  // Classify disabled, 35% opacity
  lv_obj_add_state(ui_Classify, LV_STATE_DISABLED);

  Serial.println("Main screen created.");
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
            draw_brush(ui_DrawBox, p.x, p.y, ui_theme::BRUSH_RADIUS, 100);

            // Re-enable Classify and hide hint when user starts drawing
            lv_obj_clear_state(ui_Classify, LV_STATE_DISABLED);
            lv_obj_add_flag(ui_CanvasHint, LV_OBJ_FLAG_HIDDEN);
        }
    }
    else if (code == LV_EVENT_PRESSING) {
        if (get_point_on_obj(ui_DrawBox, &p)) {
            if (has_prev) {
                draw_line_on_canvas(ui_DrawBox, prev_x, prev_y, p.x, p.y, ui_theme::BRUSH_RADIUS, 100);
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

void clean_event_cb(lv_event_t *e)
{
  if (lv_event_get_code(e) == LV_EVENT_CLICKED)
  {
    lv_canvas_fill_bg(ui_DrawBox, lv_color_hex(ui_theme::SURFACE), LV_OPA_100);

    lv_label_set_text(ui_DigitLabel, "-");
    lv_obj_set_style_text_color(ui_DigitLabel, lv_color_hex(ui_theme::TEXT_EMPTY), LV_PART_MAIN | LV_STATE_DEFAULT);

    lv_label_set_text(ui_ProbLabel, "--");
    lv_obj_set_style_text_color(ui_ProbLabel, lv_color_hex(ui_theme::TEXT_EMPTY), LV_PART_MAIN | LV_STATE_DEFAULT);

    // Hide Top 3 on clear
    for (int i = 0; i < 3; i++)
    {
      lv_obj_add_flag(ui_Top3Digit[i], LV_OBJ_FLAG_HIDDEN);
      lv_obj_add_flag(ui_Top3Bar[i], LV_OBJ_FLAG_HIDDEN);
      lv_obj_add_flag(ui_Top3Pct[i], LV_OBJ_FLAG_HIDDEN);
    }

    lv_label_set_text(ui_TimeLabel, "-- ms");
    lv_obj_set_style_text_color(ui_TimeLabel, lv_color_hex(ui_theme::TEXT_EMPTY), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_TimeDot, lv_color_hex(ui_theme::BORDER_CANVAS), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_TimeDot, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_TimeDot, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    lv_obj_add_state(ui_Classify, LV_STATE_DISABLED);
    lv_obj_set_style_bg_opa(ui_Classify, 89, LV_PART_MAIN | LV_STATE_DEFAULT);

    lv_obj_clear_flag(ui_CanvasHint, LV_OBJ_FLAG_HIDDEN);
    lv_obj_invalidate(ui_DrawBox);
  }
}

void classify_event_cb(lv_event_t *e)
{
  if (lv_event_get_code(e) == LV_EVENT_CLICKED)
  {
    String pd, pb;
    int8_t pvec[LABEL_SIZE];
    int ms = inference(canv_buf, pd, pb, pvec);

    // Digit and confidence
    lv_label_set_text(ui_DigitLabel, pd.c_str());
    lv_obj_set_style_text_color(ui_DigitLabel, lv_color_hex(ui_theme::TEXT), LV_PART_MAIN | LV_STATE_DEFAULT);

    lv_label_set_text(ui_ProbLabel, pb.c_str());
    lv_obj_set_style_text_color(ui_ProbLabel, lv_color_hex(ui_theme::TEXT), LV_PART_MAIN | LV_STATE_DEFAULT);

    // Top 3: find indices of the 3 highest percentages
    int8_t top_idx[3] = {-1, -1, -1};
    int8_t top_val[3] = {0, 0, 0};

    for (int i = 0; i < LABEL_SIZE; i++)
    {
      int8_t v = pvec[i];
      if (v < 0) v = 0;
      for (int t = 0; t < 3; t++)
      {
        if (v > top_val[t])
        {
          // shift lower ones down
          for (int s = 2; s > t; s--)
          {
            top_idx[s] = top_idx[s - 1];
            top_val[s] = top_val[s - 1];
          }
          top_idx[t] = i;
          top_val[t] = v;
          break;
        }
      }
    }

    for (int i = 0; i < 3; i++)
    {
      if (top_idx[i] >= 0)
      {
        char d[2] = {char('0' + top_idx[i]), '\0'};
        lv_label_set_text(ui_Top3Digit[i], d);
        lv_obj_set_style_text_color(ui_Top3Digit[i], bar_text_colors[i], LV_PART_MAIN | LV_STATE_DEFAULT);

        char pct[8];
        snprintf(pct, sizeof(pct), "%d%%", top_val[i]);
        lv_label_set_text(ui_Top3Pct[i], pct);
        lv_obj_set_style_text_color(ui_Top3Pct[i], bar_text_colors[i], LV_PART_MAIN | LV_STATE_DEFAULT);

        // Animates the bar to the percentage value
        lv_bar_set_value(ui_Top3Bar[i], top_val[i], LV_ANIM_ON);
      }
      else
      {
        lv_label_set_text(ui_Top3Digit[i], "-");
        lv_obj_set_style_text_color(ui_Top3Digit[i], bar_text_colors[i], LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_label_set_text(ui_Top3Pct[i], "--");
        lv_obj_set_style_text_color(ui_Top3Pct[i], bar_text_colors[i], LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_bar_set_value(ui_Top3Bar[i], 0, LV_ANIM_OFF);
      }

      // Shows the Top 3 components after the classification
      lv_obj_clear_flag(ui_Top3Digit[i], LV_OBJ_FLAG_HIDDEN);
      lv_obj_clear_flag(ui_Top3Bar[i], LV_OBJ_FLAG_HIDDEN);
      lv_obj_clear_flag(ui_Top3Pct[i], LV_OBJ_FLAG_HIDDEN);
    }

    // Inference time
    char time_str[16];
    snprintf(time_str, sizeof(time_str), "%d ms", ms);
    lv_label_set_text(ui_TimeLabel, time_str);
    lv_obj_set_style_text_color(ui_TimeLabel, lv_color_hex(ui_theme::TEXT), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_TimeDot, lv_color_hex(ui_theme::ACCENT), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_TimeDot, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_TimeDot, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    // Enable Classify button
    lv_obj_clear_state(ui_Classify, LV_STATE_DISABLED);

    // Hide canvas hint
    lv_obj_add_flag(ui_CanvasHint, LV_OBJ_FLAG_HIDDEN);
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

void draw_line_on_canvas(lv_obj_t *cv, int x0, int y0, int x1, int y1, uint8_t radius, uint8_t gray)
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

      // Write to buffer L8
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
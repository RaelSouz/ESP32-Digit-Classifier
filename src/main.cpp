#include "ui.h"
#include "model.h"
#include "models/model_int8.h"

void setup()
{
  Serial.begin(115200);
  ui_init();
  model_init(model_int8_tflite);
}

void loop()
{
  lv_task_handler();
  lv_tick_inc(5);
  delay(5);
}
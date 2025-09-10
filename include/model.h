#pragma once
#include "config.h"
#include <Arduino.h>
#include "tensorflow/lite/micro/all_ops_resolver.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/schema/schema_generated.h"
#include "tensorflow/lite/micro/micro_error_reporter.h"

extern uint8_t *tensor_arena;

extern tflite::MicroInterpreter *interpreter;
extern tflite::ErrorReporter *error_reporter;
extern TfLiteTensor *input;
extern TfLiteTensor *output;

void model_init(const void *buf);
void inference(uint16_t *in, String &pred, String &prob, int8_t (&pvec)[LABEL_SIZE]);
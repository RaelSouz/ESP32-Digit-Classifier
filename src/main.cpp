#include <Arduino.h>
#include "model/model_int8.cc"
#include "model/sample/mnist_sample.h"
#include "tensorflow/lite/micro/all_ops_resolver.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/schema/schema_generated.h"
#include "tensorflow/lite/micro/micro_error_reporter.h"

// Arena de memória para o modelo
constexpr int kTensorArenaSize = 38 * 1024; // Ajuste o tamanho do modelo (Exemplo para 38 KB).
uint8_t tensor_arena[kTensorArenaSize];

tflite::MicroInterpreter* interpreter;
tflite::ErrorReporter* error_reporter;
TfLiteTensor* input;
TfLiteTensor* output;

void setup() { 
  Serial.begin(115200);
  Serial.println("Inicializando modelo TFLite.");

  // Carregar modelo
  const tflite::Model* model = tflite::GetModel(model_int8_tflite);
  if(model->version() != TFLITE_SCHEMA_VERSION) {
    Serial.println("Versão do modelo incompatível");
    while(true);
  }

  // Resolver de operações
  static tflite::AllOpsResolver resolver;

  // Reporter de erros
  static tflite::MicroErrorReporter micro_error_reporter;
  error_reporter = &micro_error_reporter;

  // Criar intérprete
  static tflite::MicroInterpreter static_interpreter(
    model, resolver, tensor_arena, kTensorArenaSize, error_reporter
  );
  interpreter = &static_interpreter;

  if(interpreter->AllocateTensors() != kTfLiteOk) {
    Serial.println("Falha ao alocar tensores!");
    while(true);
  }

  // Ponteiros para input e output
  input = interpreter->input(0);
  output = interpreter->output(0);

  Serial.println("Modelo carregado com sucesso!");
}

void loop() {
  // Quantizar entrada
  const float in_scale = input->params.scale;
  const int   in_zero  = input->params.zero_point;

  for (int i = 0; i < MNIST_SAMPLE_LEN; i++) {
    int q = (int)lrintf(mnist_sample[i] / in_scale + in_zero);
    if (q < -128) q = -128;
    if (q >  127) q =  127;
    input->data.int8[i] = (int8_t)q;
  }

  // Rodar inferência
  if (interpreter->Invoke() != kTfLiteOk) {
    Serial.println("Erro na inferência!");
    delay(2000);
    return;
  }

  // Desquantizar saída e pegar predição
  const float out_scale = output->params.scale;
  const int   out_zero  = output->params.zero_point;

  int predicted = 0;
  float max_val = -1e30f;

  Serial.print("Output: ");
  for (int i = 0; i < output->bytes; i++) {
    float real = (output->data.int8[i] - out_zero) * out_scale;
    Serial.printf("%.6f ", real);
    if (real > max_val) {
      max_val = real;
      predicted = i;
    }
  }
  Serial.println();

  Serial.printf("Predição: %d (confiança %.3f), Label real: %d\n",
                predicted, max_val, MNIST_SAMPLE_LABEL);

  while (true) delay(4000);
}

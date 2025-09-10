#include <Arduino.h>
#include "models/model_int8.h"
#include "models/sample/mnist_sample.h"
#include "tensorflow/lite/micro/all_ops_resolver.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/schema/schema_generated.h"
#include "tensorflow/lite/micro/micro_error_reporter.h"

// Arena de memória para o modelo
constexpr int kTensorArenaSize = 38 * 1024; // Ajuste o tamanho do modelo (Exemplo para 38 KB).
uint8_t tensor_arena[kTensorArenaSize];

tflite::MicroInterpreter *interpreter;
tflite::ErrorReporter *error_reporter;
TfLiteTensor *input;
TfLiteTensor *output;

void inference();

void setup()
{
  Serial.begin(115200);
  Serial.println("Inicializando modelo TFLite.");

  // Carregar modelo
  const tflite::Model *model = tflite::GetModel(model_int8_tflite);
  if (model->version() != TFLITE_SCHEMA_VERSION)
  {
    Serial.println("Versão do modelo incompatível");
    while (true)
      ;
  }

  // Resolver de operações
  static tflite::AllOpsResolver resolver;

  // Reporter de erros
  static tflite::MicroErrorReporter micro_error_reporter;
  error_reporter = &micro_error_reporter;

  // Criar intérprete
  static tflite::MicroInterpreter static_interpreter(
      model, resolver, tensor_arena, kTensorArenaSize, error_reporter);
  interpreter = &static_interpreter;

  if (interpreter->AllocateTensors() != kTfLiteOk)
  {
    Serial.println("Falha ao alocar tensores!");
    while (true)
      ;
  }

  // Ponteiros para input e output
  input = interpreter->input(0);
  output = interpreter->output(0);

  Serial.println("Modelo carregado com sucesso!");

  inference();
}

void loop()
{
  delay(5000);
}

void inference()
{
  // Quantizar entrada
  float in_s = input->params.scale;
  int in_z = input->params.zero_point;

  for (int i = 0; i < MNIST_SAMPLE_LEN; i++)
  {
    int q = (int)lrintf(mnist_sample[i] / in_s + in_z);
    q = q < -128 ? -128 : (q > 127 ? 127 : q);
    input->data.int8[i] = (int8_t)q;
  }

  // Inferência
  if (interpreter->Invoke() != kTfLiteOk)
  {
    Serial.println("Erro na inferência!");
    delay(2000);
    return;
  }

  // Desquantizar saída e pegar predição
  float out_s = output->params.scale;
  int out_z = output->params.zero_point;

  int pred = 0;
  float maxv = -1e30f;

  Serial.print("Saída: ");
  for (int i = 0; i < output->bytes; i++)
  {
    float val = (output->data.int8[i] - out_z) * out_s;
    Serial.printf("%.6f ", val);
    if (val > maxv)
    {
      maxv = val;
      pred = i;
    }
  }
  Serial.println();

  Serial.printf("Predição: %d (confiança %d%%)\n", pred, (int)(maxv * 100));
}
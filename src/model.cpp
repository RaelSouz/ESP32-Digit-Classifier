#include "model.h"
#include <esp_timer.h>

uint8_t *tensor_arena;

tflite::MicroInterpreter *interpreter;
tflite::ErrorReporter *error_reporter;
TfLiteTensor *input;
TfLiteTensor *output;

void downscale_canvas_to_input(void *buf)
{
    float xscale = (float)CANVAS_WIDTH / MNIST_SIZE;
    float yscale = (float)CANVAS_HEIGHT / MNIST_SIZE;

    int8_t *data = input->data.int8;

    for (int y = 0; y < MNIST_SIZE; y++)
    {
        for (int x = 0; x < MNIST_SIZE; x++)
        {
            int xs = x * xscale;
            int xe = (x + 1) * xscale;
            int ys = y * yscale;
            int ye = (y + 1) * yscale;
            if (xe >= CANVAS_WIDTH)
                xe = CANVAS_WIDTH - 1;
            if (ye >= CANVAS_HEIGHT)
                ye = CANVAS_HEIGHT - 1;

            float max_val = 0.0f;
            for (int j = ys; j < ye; j++)
                for (int i = xs; i < xe; i++)
                {
                    // Modelo espera: branco=0, preto=1  →  invertemos
                    uint8_t gray = ((uint8_t *)buf)[j * CANVAS_WIDTH + i];
                    float px = 1.0f - gray / 255.0f;
                    if (px > max_val)
                        max_val = px;
                }

            // Quantização int8 do TFLite Micro
            float in_s = input->params.scale;
            int in_z = input->params.zero_point;
            int8_t quant_val = (int8_t)(max_val / in_s + in_z);

            data[y * MNIST_SIZE + x] = quant_val;
        }
    }
}

void model_init(const void *buf)
{
    // TFLite arena na heap
    tensor_arena = (uint8_t *)malloc(ARENA_SIZE);

    if (!tensor_arena)
    {
        Serial.println("Falha ao alocar tensor_arena!");
    }

    // Carrega o modelo
    const tflite::Model *model = tflite::GetModel(buf);
    if (model->version() != TFLITE_SCHEMA_VERSION)
    {
        Serial.println("Versão do modelo incompatível");
    }

    // Resolver de operações
    static tflite::AllOpsResolver resolver;

    // Reporter de erros
    static tflite::MicroErrorReporter micro_error_reporter;
    error_reporter = &micro_error_reporter;

    // Criar intérprete
    static tflite::MicroInterpreter static_interpreter(
        model, resolver, tensor_arena, ARENA_SIZE, error_reporter);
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
    Serial.printf("RAM disponível: %dkb\n", (ESP.getFreeHeap() / 1024));
}

void inference(uint8_t *in, String &pred, String &prob, int8_t (&pvec)[LABEL_SIZE])
{
    // Pré-processamento da entrada
    downscale_canvas_to_input(in);

    // Rodar inferência
    int64_t start_us = esp_timer_get_time();
    if (interpreter->Invoke() != kTfLiteOk)
    {
        Serial.println("Erro na inferência!");
        delay(2000);
        return;
    }
    int64_t end_us = esp_timer_get_time();
    int elapsed_ms = (int)((end_us - start_us) / 1000);
    Serial.printf("Inferência: %d ms (%lld us)\n", elapsed_ms, end_us - start_us);

    // Desquantizar saída e pegar predição
    float out_s = output->params.scale;
    int out_z = output->params.zero_point;

    int top_pred = 0;
    float maxv = -1e30f;

    Serial.print("Saída: ");
    for (int i = 0; i < LABEL_SIZE; i++)
    {
        float val = (output->data.int8[i] - out_z) * out_s;

        // Converter para int8 percentual (0..100)
        pvec[i] = (int8_t)(val * 100.0f);

        if (val > maxv)
        {
            maxv = val;
            top_pred = i;
        }

        Serial.printf("%.4f ", val);
    }
    Serial.println();

    // Preencher strings para display e log
    pred = String(top_pred);
    prob = String(maxv * 100.0f, 1) + "%";

    Serial.printf("Predição: %d (confiança %d%%)\n", top_pred, (int)(maxv * 100));
}
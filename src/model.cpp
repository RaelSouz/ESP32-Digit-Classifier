#include "model.h"

uint8_t *tensor_arena;

tflite::MicroInterpreter *interpreter;
tflite::ErrorReporter *error_reporter;
TfLiteTensor *input;
TfLiteTensor *output;

static inline float px_to_float(uint16_t *buf, size_t buf_w, int x, int y)
{
    uint16_t raw_px = buf[y * buf_w + x]; // pixel em RGB565

    uint8_t r = (uint8_t)((raw_px >> 11) * 255 / 31);
    uint8_t g = (uint8_t)(((raw_px >> 5) & 0x3F) * 255 / 63);
    uint8_t b = (uint8_t)((raw_px & 0x1F) * 255 / 31);

    uint8_t gray8 = (uint8_t)(0.299f * r + 0.587f * g + 0.114f * b);

    // Normalizar e inverter: branco=0, preto=1
    return 1.0f - gray8 / 255.0f;
}

void downscale_canvas_to_input(uint16_t *buf)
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
                    float px = px_to_float(buf, CANVAS_WIDTH, i, j);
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

void inference(uint16_t *in, String &pred, String &prob, int8_t (&pvec)[LABEL_SIZE])
{
    // Pré-processamento da entrada
    downscale_canvas_to_input(in);

    // Rodar inferência
    unsigned long sTime, eTime;
    sTime = millis();
    if (interpreter->Invoke() != kTfLiteOk)
    {
        Serial.println("Erro na inferência!");
        delay(2000);
        return;
    }
    else
    {
        eTime = millis();
        Serial.printf("Inferência realizada com sucesso! (%dms)\n", eTime - sTime);
    }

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

        Serial.printf("%.6f ", val);
    }
    Serial.println();

    // Preencher strings para display e log
    pred = String(top_pred);
    prob = String(maxv * 100.0f, 1) + "%";

    Serial.printf("Predição: %d (confiança %d%%)\n", top_pred, (int)(maxv * 100));
}
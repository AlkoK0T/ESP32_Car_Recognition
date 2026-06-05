#include <esp_camera.h>

#include <Chirale_TensorFlowLite.h>

#include "model.h"

#include "tensorflow/lite/micro/all_ops_resolver.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/schema/schema_generated.h"

//
// AI Thinker ESP32-CAM
//

#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0

#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27

#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5

#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

constexpr int kTensorArenaSize = 700 * 1024;

uint8_t* tensorArena;

const tflite::Model* model = nullptr;
tflite::MicroInterpreter* interpreter = nullptr;

TfLiteTensor* input = nullptr;
TfLiteTensor* output = nullptr;

bool initCamera()
{
    camera_config_t config;

    config.ledc_channel = LEDC_CHANNEL_0;
    config.ledc_timer = LEDC_TIMER_0;

    config.pin_d0 = Y2_GPIO_NUM;
    config.pin_d1 = Y3_GPIO_NUM;
    config.pin_d2 = Y4_GPIO_NUM;
    config.pin_d3 = Y5_GPIO_NUM;
    config.pin_d4 = Y6_GPIO_NUM;
    config.pin_d5 = Y7_GPIO_NUM;
    config.pin_d6 = Y8_GPIO_NUM;
    config.pin_d7 = Y9_GPIO_NUM;

    config.pin_xclk = XCLK_GPIO_NUM;
    config.pin_pclk = PCLK_GPIO_NUM;
    config.pin_vsync = VSYNC_GPIO_NUM;
    config.pin_href = HREF_GPIO_NUM;

    config.pin_sscb_sda = SIOD_GPIO_NUM;
    config.pin_sscb_scl = SIOC_GPIO_NUM;

    config.pin_pwdn = PWDN_GPIO_NUM;
    config.pin_reset = RESET_GPIO_NUM;

    config.xclk_freq_hz = 20000000;

    config.pixel_format = PIXFORMAT_GRAYSCALE;

    config.frame_size = FRAMESIZE_96X96;

    config.jpeg_quality = 12;

    config.fb_count = 1;

    esp_err_t err = esp_camera_init(&config);

    if (err != ESP_OK)
    {
        Serial.printf(
            "Camera init failed: %d\n",
            err
        );
        return false;
    }

    return true;
}

bool initModel()
{
    tensorArena =
        (uint8_t*)ps_malloc(kTensorArenaSize);

    if (!tensorArena)
    {
        Serial.println("PSRAM alloc failed");
        return false;
    }

    model = tflite::GetModel(model_data);

    if (model->version() != TFLITE_SCHEMA_VERSION)
    {
        Serial.println("Schema mismatch");
        return false;
    }

    static tflite::AllOpsResolver resolver;

    interpreter =
        new tflite::MicroInterpreter(
            model,
            resolver,
            tensorArena,
            kTensorArenaSize
        );

    if (interpreter->AllocateTensors() != kTfLiteOk)
    {
        Serial.println(
            "AllocateTensors failed"
        );
        return false;
    }

    input = interpreter->input(0);
    output = interpreter->output(0);

    Serial.println("Model loaded");

    Serial.print("Input bytes: ");
    Serial.println(input->bytes);

    return true;
}

void setup()
{
    Serial.begin(115200);

    delay(3000);

    Serial.println();
    Serial.println("Starting...");

    if (!psramFound())
    {
        Serial.println(
            "PSRAM NOT FOUND"
        );
        while (true);
    }

    Serial.println("PSRAM OK");

    if (!initCamera())
    {
        while (true);
    }

    Serial.println("Camera OK");

    if (!initModel())
    {
        while (true);
    }

    Serial.println("Ready");
}

void loop()
{
    camera_fb_t* fb =
        esp_camera_fb_get();

    if (!fb)
    {
        Serial.println(
            "Capture failed"
        );
        delay(1000);
        return;
    }

    if (fb->len < 96 * 96)
    {
        Serial.println(
            "Frame too small"
        );

        esp_camera_fb_return(fb);

        delay(1000);
        return;
    }

    for (int i = 0; i < 96 * 96; i++)
    {
        input->data.f[i] =
            (float)fb->buf[i];
    }

    esp_camera_fb_return(fb);

    if (interpreter->Invoke() != kTfLiteOk)
    {
        Serial.println(
            "Invoke failed"
        );

        delay(1000);
        return;
    }

    float p = output->data.f[0];

    Serial.print("No Car: ");
    Serial.print(p, 4);

    Serial.print(" | Car: ");
    Serial.println(
        1.0f - p,
        4
    );

    if (p < 0.5f)
    {
        Serial.println(">>> CAR");
    }
    else
    {
        Serial.println(">>> NO CAR");
    }

    Serial.println();

    delay(1000);
}
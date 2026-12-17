#include <driver/i2s.h>
#include <math.h>

#define I2S_PORT I2S_NUM_1

#define MIC_BCLK 14
#define MIC_LRCL 15
#define MIC_DOUT 32

int32_t dc_offset = 0;

void setup() {
  Serial.begin(115200);
  delay(1000);

  i2s_config_t i2s_config = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
    .sample_rate = 16000,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT,
    .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
    .communication_format = I2S_COMM_FORMAT_I2S,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = 8,
    .dma_buf_len = 256,
    .use_apll = false,
    .tx_desc_auto_clear = false,
    .fixed_mclk = 0
  };

  i2s_pin_config_t pin_config = {
    .bck_io_num = MIC_BCLK,
    .ws_io_num = MIC_LRCL,
    .data_out_num = -1,
    .data_in_num = MIC_DOUT
  };

  i2s_driver_install(I2S_PORT, &i2s_config, 0, NULL);
  i2s_set_pin(I2S_PORT, &pin_config);

  Serial.println("ðŸŽ¤ INMP441 STABLE TEST");
}

void loop() {
  int32_t samples[256];
  size_t bytesRead;

  i2s_read(I2S_PORT, samples, sizeof(samples), &bytesRead, portMAX_DELAY);

  int count = bytesRead / 4;

  // === DC OFFSET ESTIMATION ===
  int64_t sum = 0;
  for (int i = 0; i < count; i++) {
    sum += samples[i];
  }
  dc_offset = sum / count;

  // === PEAK AMPLITUDE ===
  int32_t peak = 0;
  for (int i = 0; i < count; i++) {
    int32_t v = abs(samples[i] - dc_offset);
    if (v > peak) peak = v;
  }

  float level = peak / 2147483648.0;

  Serial.print("MIC LEVEL: ");
  Serial.println(level, 6);

  delay(100);
}


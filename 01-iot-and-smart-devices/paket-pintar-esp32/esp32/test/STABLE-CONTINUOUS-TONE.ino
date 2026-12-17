#include "AudioTools.h"
#include <math.h>

#define I2S_BCLK 26
#define I2S_LRC  25
#define I2S_DOUT 27

I2SStream i2s;

#define SAMPLE_RATE 16000
#define BUFFER_SAMPLES 256

int16_t buffer[BUFFER_SAMPLES * 2]; // stereo

void setup() {
  Serial.begin(115200);

  auto cfg = i2s.defaultConfig(TX_MODE);
  cfg.sample_rate = SAMPLE_RATE;
  cfg.bits_per_sample = 16;
  cfg.channels = 2;
  cfg.buffer_size = 1024;
  cfg.buffer_count = 8;

  cfg.pin_bck = I2S_BCLK;
  cfg.pin_ws  = I2S_LRC;
  cfg.pin_data = I2S_DOUT;

  i2s.begin(cfg);
  Serial.println("ðŸ”Š STABLE CONTINUOUS TONE");
}

void loop() {
  static float phase = 0;

  for (int i = 0; i < BUFFER_SAMPLES; i++) {
    int16_t s = sin(phase) * 5000;
    phase += 2.0 * PI * 440 / SAMPLE_RATE;
    buffer[i * 2] = s;
    buffer[i * 2 + 1] = s;
  }

  i2s.write((uint8_t*)buffer, sizeof(buffer));
}


#include <Arduino.h>
#include <I2S.h>
#define SAMPLERATE 24000

#define pBCLK 8 
#define pWS (pBCLK+1)
#define pDOUT 10
I2S DAC(OUTPUT, pBCLK, pDOUT);

// One render block == one I2S buffer == kBlockSize stereo frames.
#define kBlockSize 64   /* must be a multiple of the engine internal block size (_N_ = 64) */

#include "picodexed.h"

uint8_t fmpiano_sysex[163] = {  // Full SysEx voice frame: F0 43 00 00 01 1B <155 data> <checksum> F7
  240, 67, 0, 0, 1, 27, 95, 29,
  20, 50, 99, 95, 0, 0, 41, 0,
  19, 0, 0, 3, 0, 6, 79, 0,
  1, 0, 14, 95, 20, 20, 50, 99,
  95, 0, 0, 0, 0, 0, 0, 0,
  3, 0, 0, 99, 0, 1, 0, 0,
  95, 29, 20, 50, 99, 95, 0, 0,
  0, 0, 0, 0, 0, 3, 0, 6,
  89, 0, 1, 0, 7, 95, 20, 20,
  50, 99, 95, 0, 0, 0, 0, 0,
  0, 0, 3, 0, 2, 99, 0, 1,
  0, 7, 95, 50, 35, 78, 99, 75,
  0, 0, 0, 0, 0, 0, 0, 3,
  0, 7, 58, 0, 14, 0, 7, 96,
  25, 25, 67, 99, 75, 0, 0, 0,
  0, 0, 0, 0, 3, 0, 2, 99,
  0, 1, 0, 10, 94, 67, 95, 60,
  50, 50, 50, 50, 4, 6, 0, 34,
  33, 0, 0, 0, 4, 3, 24, 70,
  77, 45, 80, 73, 65, 78, 79, 0,
  0, 120, 247
}; // FM-Piano

CPicoDexed picoDexed;

void setup()
{
  picoDexed.Init();                 // MIDI UART + voice table 
  // Load the FM-Piano voice for a recognisable timbre (optional):
  //picoDexed.loadVoiceParameters(fmpiano_sysex);

  // ----  SELF-TEST: play middle C for ~1.5 s on boot (remove after testing) ----
  picoDexed.keydown(60, 100);
  delay(1500);
  picoDexed.keyup(60);
}

//  CORE 0  --  MIDI in + engine control
void loop()
{
  picoDexed.Process();              // parse MIDI -> engine (spin-locked)
}

void setup1()
{
  DAC.setBuffers(4, kBlockSize);    // 4 buffers x 64 stereo frames (10.7 ms latency)
  DAC.setFrequency(SAMPLERATE);
  DAC.begin();                      // DMA IRQ enabled on core 1
}

//  CORE 1  --  audio render -> I2S
void loop1()
{
  if (DAC.availableForWrite() >= kBlockSize * 4) {   // bytes = frames*4
    static int16_t smp[kBlockSize];
    CPicoDexed::SampleCallback(smp, kBlockSize);     // render mono (spin-locked)
    for (size_t i = 0; i < kBlockSize; i++)
      DAC.write16(smp[i], smp[i]);                    // mono -> L/R, one word each
  }
}

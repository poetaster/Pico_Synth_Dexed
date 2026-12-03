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

//  Test voices in full SysEx format:
//  F0 43 00 00 01 1B <155 voice data bytes> <checksum> F7
uint8_t test_sysex[][163] = {
  { // FM-PIANO
  240,  67,   0,   0,   1,  27,  95,  29,
  20,  50,  99,  95,   0,   0,  41,   0,
  19,   0,   0,   3,   0,   6,  79,   0,
   1,   0,  14,  95,  20,  20,  50,  99,
  95,   0,   0,   0,   0,   0,   0,   0,
   3,   0,   0,  99,   0,   1,   0,   0,
  95,  29,  20,  50,  99,  95,   0,   0,
   0,   0,   0,   0,   0,   3,   0,   6,
  89,   0,   1,   0,   7,  95,  20,  20,
  50,  99,  95,   0,   0,   0,   0,   0,
   0,   0,   3,   0,   2,  99,   0,   1,
   0,   7,  95,  50,  35,  78,  99,  75,
   0,   0,   0,   0,   0,   0,   0,   3,
   0,   7,  58,   0,  14,   0,   7,  96,
  25,  25,  67,  99,  75,   0,   0,   0,
   0,   0,   0,   0,   3,   0,   2,  99,
   0,   1,   0,  10,  94,  67,  95,  60,
  50,  50,  50,  50,   4,   6,   0,  34,
  33,   0,   0,   0,   4,   3,  24,  70,
  77,  45,  80,  73,  65,  78,  79,   0,
   0,  120,  247
  },
  { // TEST1
  240,  67,   0,   0,   1,  27,  99,  38,
  25,  41,  99,  72,  72,   0,  39,   0,
   1,   3,   3,   0,   0,   1,  82,   0,
   2,   0,  14,  99,  39,  25,  33,  99,
  71,  64,   0,  39,   0,   0,   3,   3,
   0,   0,   0,  99,   0,   2,   0,  14,
  99,  76,  99,  47,  99,  88,  96,   0,
  39,   0,   0,   3,   3,   0,   0,   0,
   0,   0,   1,   0,  14,  99,  39,  25,
  33,  99,  71,  64,   0,  39,   0,   1,
   3,   3,   0,   0,   1,   0,   0,   2,
   0,   7,  99,  38,  25,  36,  99,  72,
  72,   0,  39,   0,   0,   3,   3,   0,
   0,   0,   0,   0,   4,   0,   7,  99,
  76,  99,  47,  99,  88,  96,   0,  39,
   0,   0,   3,   3,   0,   0,   0,   0,
   0,   1,   0,   7,  84,  95,  95,  60,
  50,  50,  50,  50,   4,   6,   1,  37,
   0,   0,   0,   0,   0,   4,  24,  84,
  69,  83,  84,  49,  32,  32,  32,  32,
  32,  112,  247
  },
  { // TEST2
  240,  67,   0,   0,   1,  27,  99,  38,
  25,  41,  99,  72,  72,   0,  39,   0,
   1,   3,   3,   0,   0,   1,  82,   0,
   2,   0,  14,  99,  39,  25,  33,  99,
  71,  64,   0,  39,   0,   0,   3,   3,
   0,   0,   0,  99,   0,   2,   0,  14,
  99,  76,  99,  47,  99,  88,  96,   0,
  39,   0,   0,   3,   3,   0,   0,   0,
   0,   0,   1,   0,  14,  99,  39,  25,
  33,  99,  71,  64,   0,  39,   0,   1,
   3,   3,   0,   0,   1,   0,   0,   2,
   0,   7,  99,  38,  25,  36,  99,  72,
  72,   0,  39,   0,   0,   3,   3,   0,
   0,   0,   0,   0,   4,   0,   7,  99,
  76,  99,  47,  99,  88,  96,   0,  39,
   0,   0,   3,   3,   0,   0,   0,   0,
   0,   1,   0,   7,  84,  95,  95,  60,
  50,  50,  50,  50,   5,   6,   1,  37,
   0,   0,   0,   0,   0,   4,  24,  84,
  69,  83,  84,  50,  32,  32,  32,  32,
  32,  110,  247
  },
  { // FB Algo 1
  240,  67,   0,   0,   1,  27,  68,  38,
  16,  28,  99,  99,  99,   0,  39,   0,
   1,   3,   3,   0,   2,   0,  67,   0,
   1,   0,  14,  66,  36,  19,  33,  99,
  93,  76,   0,  39,   0,   0,   3,   3,
   0,   0,   0,  77,   0,   1,   0,  14,
  77,  76,  99,  42,  84,  88,  96,   0,
  39,   0,   0,   3,   3,   0,   0,   1,
  99,   0,   1,   0,  14,  99,  39,  25,
  33,  99,  71,  64,   0,  39,   0,   1,
   3,   3,   0,   0,   1,   0,   0,   2,
   0,   7,  99,  38,  25,  36,  99,  72,
  72,   0,  39,   0,   0,   3,   3,   0,
   0,   0,   0,   0,   4,   0,   7,  99,
  76,  99,  47,  99,  88,  96,   0,  39,
   0,   0,   3,   3,   0,   0,   0,   0,
   0,   1,   0,   7,  84,  95,  95,  60,
  50,  50,  50,  50,   2,   7,   1,  10,
  47,   0,  94,   1,   4,   4,  24,  70,
  66,  32,  65,  108,  103,  111,  32,  49,
  32,  98,  247
  },
  { // FB Algo 2
  240,  67,   0,   0,   1,  27,  68,  38,
  16,  28,  99,  99,  99,   0,  39,   0,
   1,   3,   3,   0,   2,   0,  67,   0,
   1,   0,  14,  66,  36,  19,  33,  99,
  93,  76,   0,  39,   0,   0,   3,   3,
   0,   0,   0,  77,   0,   1,   0,  14,
  77,  76,  99,  42,  84,  88,  96,   0,
  39,   0,   0,   3,   3,   0,   0,   1,
  99,   0,   1,   0,  14,  99,  39,  25,
  33,  99,  71,  64,   0,  39,   0,   1,
   3,   3,   0,   0,   1,   0,   0,   2,
   0,   7,  99,  38,  25,  36,  99,  72,
  72,   0,  39,   0,   0,   3,   3,   0,
   0,   0,   0,   0,   4,   0,   7,  99,
  76,  99,  47,  99,  88,  96,   0,  39,
   0,   0,   3,   3,   0,   0,   0,   0,
   0,   1,   0,   7,  84,  95,  95,  60,
  50,  50,  50,  50,   3,   7,   1,  10,
  47,   0,  94,   1,   4,   4,  24,  70,
  66,  32,  65,  108,  103,  111,  32,  50,
  32,  96,  247
  },
};

CPicoDexed picoDexed;

void setup()
{
  picoDexed.Init();                 // MIDI UART + voice table 

  //      SELF-TEST: play middle C for ~1.5 s on boot (remove after testing)
  picoDexed.keydown(60, 100);
  delay(1500);
  picoDexed.keyup(60);
}

//  CORE 0  --  MIDI in + engine control
void loop()
{
  picoDexed.Process();              // parse MIDI -> engine (spin-locked)

  static uint8_t count;
  char name[11];

  picoDexed.loadVoiceParameters(test_sysex[count % 5]);
  picoDexed.GetVoiceName(name);
  Serial.printf("\nDexed voice changed to: %d (%s)\n", count % 5, name);

  // Demo both FM engines (Msfa and MkI) with the same voice.
  for (uint8_t engine = MSFA; engine <= MKI; engine++) {
    picoDexed.setEngineType(engine);
    delay(100);
    Serial.printf("Engine changed to: %d\n", picoDexed.getEngineType());

    Serial.println("Key-Down");
    picoDexed.keydown(48, 100);
    delay(100);
    picoDexed.keydown(52, 100);
    delay(100);
    picoDexed.keydown(55, 100);
    delay(100);
    picoDexed.keydown(60, 100);
    delay(2000);

    Serial.println("Key-Up");
    picoDexed.keyup(48);
    picoDexed.keyup(52);
    picoDexed.keyup(55);
    picoDexed.keyup(60);
    delay(2000);
  }

  count++;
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

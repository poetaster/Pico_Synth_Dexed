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

CPicoDexed picoDexed;

void setup()
{
  randomSeed(analogRead(0));
  picoDexed.Init();                 // MIDI UART + voice table (bank 0, voice 0)

  //      SELF-TEST: play middle C for ~1.5 s on boot (remove after testing)
  picoDexed.keydown(60, 100);
  delay(1500);
  picoDexed.keyup(60);
}

//  CORE 0  --  MIDI in + engine control
void loop()
{
  picoDexed.Process();              // parse MIDI -> engine (spin-locked)

  // Every 5 s, pick a random voice from a random bank and play a demo chord.
  static uint32_t last_voice = 0;
  if (millis() - last_voice >= 5000) {
    last_voice = millis();

    uint8_t bank  = random(0, picoDexed.GetNumBanks());
    uint8_t voice = random(0, picoDexed.GetNumVoices());
    picoDexed.BankSelectLSB (bank);
    picoDexed.ProgramChange (voice);

    char name[11];
    picoDexed.GetVoiceName (name);
    Serial.printf("Voice: %s (bank %d, voice %d)\n", name, bank, voice);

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
    delay(1000);
  }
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

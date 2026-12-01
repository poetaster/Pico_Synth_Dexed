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

uint8_t fmpiano_sysex[156] = {
  95, 29, 20, 50, 99, 95, 00, 00, 41, 00, 19, 00, 00, 03, 00, 06, 79, 00, 01, 00, 14, // OP6 eg_rate_1-4, level_1-4, kbd_lev_scl_brk_pt, kbd_lev_scl_lft_depth, kbd_lev_scl_rht_depth, kbd_lev_scl_lft_curve, kbd_lev_scl_rht_curve, kbd_rate_scaling, amp_mod_sensitivity, key_vel_sensitivity, operator_output_level, osc_mode, osc_freq_coarse, osc_freq_fine, osc_detune
  95, 20, 20, 50, 99, 95, 00, 00, 00, 00, 00, 00, 00, 03, 00, 00, 99, 00, 01, 00, 00, // OP5
  95, 29, 20, 50, 99, 95, 00, 00, 00, 00, 00, 00, 00, 03, 00, 06, 89, 00, 01, 00, 07, // OP4
  95, 20, 20, 50, 99, 95, 00, 00, 00, 00, 00, 00, 00, 03, 00, 02, 99, 00, 01, 00, 07, // OP3
  95, 50, 35, 78, 99, 75, 00, 00, 00, 00, 00, 00, 00, 03, 00, 07, 58, 00, 14, 00, 07, // OP2
  96, 25, 25, 67, 99, 75, 00, 00, 00, 00, 00, 00, 00, 03, 00, 02, 99, 00, 01, 00, 10, // OP1
  94, 67, 95, 60, 50, 50, 50, 50,                                                     // 4 * pitch EG rates, 4 * pitch EG level
  04, 06, 00,                                                                         // algorithm, feedback, osc sync
  34, 33, 00, 00, 00, 04,                                                             // lfo speed, lfo delay, lfo pitch_mod_depth, lfo_amp_mod_depth, lfo_sync, lfo_waveform
  03, 24,                                                                             // pitch_mod_sensitivity, transpose
  70, 77, 45, 80, 73, 65, 78, 79, 00, 00                                              // 10 * char for name ("DEFAULT   ")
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

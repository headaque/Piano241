#include "unit_osc.h"
#include "float_math.h"
#include <arm_math.h>

// Your generated headers
#include "D2_attack_L1.h"
#include "D2_loop_L1.h"
#include "D2_loop_L2.h"
#include "A2_attack_L1.h"
#include "A2_loop_L1.h"
#include "A2_loop_L2.h"
#include "F3_attack_L1.h"
#include "F3_loop_L1.h"
#include "F3_loop_L2.h"
#include "D4_attack_L1.h"
#include "D4_loop_L1.h"
#include "D4_loop_L2.h"
#include "A4_attack_L1.h"
#include "A4_loop_L1.h"
#include "A4_loop_L2.h"
#include "D6_attack_L1.h"
#include "D6_loop_L1.h"
#include "D6_loop_L2.h"

static float s_phase;
static float s_phase_loop2;
static bool s_is_looping;

static const uint8_t* s_active_attack;
static const uint8_t* s_active_loop;
static const uint8_t* s_active_loop2;

static uint32_t s_attack_len;
static uint32_t s_loop_len;
static uint32_t s_loop2_len;
static float s_sample_step;

void OSC_INIT(uint32_t platform, uint32_t api) {
  (void)platform; (void)api;
  s_phase = 0.0f;
  s_phase_loop2 = 0.0f;
  s_is_looping = false;
}

// Updated to use unit_runtime_osc_context_t as suggested by your compiler
void OSC_NOTEON(const unit_runtime_osc_context_t *const params) {
  s_phase = 0.0f;
  s_phase_loop2 = 0.0f; 
  s_is_looping = false;

  // Extract the MIDI note from the pitch (high byte)
  uint16_t pitch = params->pitch;
  uint8_t note = (pitch >> 8) & 0x7F;
  
  float root_freq = 440.0f; 
  float target_rate = 12000.0f;

  if (note < 42) { // D2
    s_active_attack = D2_attack_L1; 
    s_active_loop = D2_loop_L1; 
    s_active_loop2 = D2_loop_L2;
    s_attack_len = D2_attack_L1_len; 
    s_loop_len = D2_loop_L1_len; 
    s_loop2_len = D2_loop_L2_len;
    root_freq = 73.42f; 
    target_rate = (float)D2_attack_L1_rate;
  } else if (note < 50) { // A2
    s_active_attack = A2_attack_L1; 
    s_active_loop = A2_loop_L1; 
    s_active_loop2 = A2_loop_L2;
    s_attack_len = A2_attack_L1_len; 
    s_loop_len = A2_loop_L1_len; 
    s_loop2_len = A2_loop_L2_len;
    root_freq = 110.0f; 
    target_rate = (float)A2_attack_L1_rate;
  } else if (note < 58) { // F3
    s_active_attack = F3_attack_L1; 
    s_active_loop = F3_loop_L1; 
    s_active_loop2 = F3_loop_L2;
    s_attack_len = F3_attack_L1_len; 
    s_loop_len = F3_loop_L1_len; 
    s_loop2_len = F3_loop_L2_len;
    root_freq = 174.61f; 
    target_rate = (float)F3_attack_L1_rate;
  } else if (note < 66) { // D4
    s_active_attack = D4_attack_L1; 
    s_active_loop = D4_loop_L1; 
    s_active_loop2 = D4_loop_L2;
    s_attack_len = D4_attack_L1_len; 
    s_loop_len = D4_loop_L1_len; 
    s_loop2_len = D4_loop_L2_len;
    root_freq = 293.66f; 
    target_rate = (float)D4_attack_L1_rate;
  } else if (note < 78) { // A4
    s_active_attack = A4_attack_L1; 
    s_active_loop = A4_loop_L1; 
    s_active_loop2 = A4_loop_L2;
    s_attack_len = A4_attack_L1_len; 
    s_loop_len = A4_loop_L1_len; 
    s_loop2_len = A4_loop_L2_len;
    root_freq = 440.0f; 
    target_rate = (float)A4_attack_L1_rate;
  } else { // D6
    s_active_attack = D6_attack_L1; 
    s_active_loop = D6_loop_L1; 
    s_active_loop2 = D6_loop_L2;
    s_attack_len = D6_attack_L1_len; 
    s_loop_len = D6_loop_L1_len; 
    s_loop2_len = D6_loop_L2_len;
    root_freq = 1174.66f; 
    target_rate = (float)D6_attack_L1_rate;
  }
  
 // 1. Get the phase increment for the current note and pitch fraction
 // pitch & 0xFF is the 8-bit fine-tuning value
 float w0 = osc_w0f_for_note(note, pitch & 0xFF);

 // 2. Convert that phase increment to actual frequency
 float note_freq = w0 * 48000.0f;

 // 3. Calculate your sample step using that frequency
 s_sample_step = (note_freq / root_freq) * (target_rate / 48000.0f);
}

void OSC_CYCLE(const unit_runtime_osc_context_t *const params, int32_t *yn, const uint32_t frames) {
  (void)params;
  q31_t * __restrict y = (q31_t *)yn;

  for (uint32_t i = 0; i < frames; ++i) {
    float sig = 0.0f;

    if (!s_is_looping) {
      if (s_phase < (float)s_attack_len) {
        sig = ((float)s_active_attack[(uint32_t)s_phase] - 128.0f) / 128.0f;
        s_phase += s_sample_step;
      } else {
        s_is_looping = true;
        s_phase = 0.0f; 
        s_phase_loop2 = 0.0f;
      }
    } 
    
    if (s_is_looping) {
      uint32_t idx1 = (uint32_t)s_phase % s_loop_len;
      float sig1 = ((float)s_active_loop[idx1] - 128.0f) / 128.0f;

      uint32_t idx2 = (uint32_t)s_phase_loop2 % s_loop2_len;
      float sig2 = ((float)s_active_loop2[idx2] - 128.0f) / 128.0f;

      sig = (sig1 + sig2) * 0.5f;

      s_phase += s_sample_step;
      s_phase_loop2 += s_sample_step;
    }

    *(y++) = f32_to_q31(sig);
  }
}

void OSC_NOTEOFF(const unit_runtime_osc_context_t *const params) {
  (void)params;
}

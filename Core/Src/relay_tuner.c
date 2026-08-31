/*
 * relay_tuner.c
 *
 *  Created on: Feb 16, 2026
 *      Author: Shadi Daana
 */


#include "relay_tuner.h"
#include <math.h>
#include "usbd_cdc_if.h"

void RelayTune_Init(RelayTuneConfig *cfg)
{
  cfg->d_pct = 7.0f;
  cfg->h_pct = 1.0f;
  cfg->fs_pct = 100.0f;
  cfg->pv_min = 0.0f;
  cfg->pv_max = 360.0f;
  cfg->setpoint = 0.0f;
  cfg->cycles = 6;
  cfg->rule = TUNE_RULE_TL;
}

void RelayTune_Start(RelayTuneState *st)
{
  st->active = 1;
  st->phase = 0;
  st->half_cycles = 0;
  st->last_pv = 0.0f;
  st->last_cross_time = 0.0f;
  st->last_high_peak = 0.0f;
  st->last_low_peak = 0.0f;
  st->sum_period = 0.0f;
  st->sum_amp = 0.0f;
}

void RelayTune_Stop(RelayTuneState *st)
{
  st->active = 0;
}

int RelayTune_Update(
    RelayTuneState *st,
    const RelayTuneConfig *cfg,
    float pv,
    float t_sec,
    float *u_out,
    float *Ku,
    float *Pu)
{
  if (!st->active) return 0;
  float pv_range = cfg->pv_max - cfg->pv_min;
  float h = (cfg->h_pct / 100.0f) * pv_range;
  float d = (cfg->d_pct / 100.0f) * cfg->fs_pct;
  float sp = cfg->setpoint;

  if (st->phase == 0) {
    st->phase = 1;
    st->last_cross_time = t_sec;
    st->last_high_peak = pv;
    st->last_low_peak = pv;
    st->half_cycles = 0;
    st->sum_period = 0.0f;
    st->sum_amp = 0.0f;
  }

  // Relay logic with hysteresis
  if (pv > sp + h) {
    *u_out = -d;
  } else if (pv < sp - h) {
    *u_out = +d;
  }

  // Track peaks
  if (pv > st->last_high_peak) st->last_high_peak = pv;
  if (pv < st->last_low_peak)  st->last_low_peak = pv;

  // Detect crossing of setpoint band to measure half-cycle
  int crossed = ((st->last_pv < sp && pv >= sp) ||
                 (st->last_pv > sp && pv <= sp));
  if (crossed) {
    float dt = t_sec - st->last_cross_time;
    st->last_cross_time = t_sec;

    st->half_cycles++;
    if (st->half_cycles >= 2) {
      float period = dt * 2.0f;
      float amp = (st->last_high_peak - st->last_low_peak) / 2.0f;

      st->sum_period += period;
      st->sum_amp += amp;

      // reset peaks for next cycle
      st->last_high_peak = pv;
      st->last_low_peak = pv;
    }

    if (st->half_cycles >= (cfg->cycles * 2)) {
      float avg_period = st->sum_period / (cfg->cycles - 1);
      float avg_amp = st->sum_amp / (cfg->cycles - 1);

      if (avg_amp > 1e-6f) {
        *Ku = (4.0f * d) / (3.1415926f * avg_amp);
        *Pu = avg_period;
        st->active = 0;
        return 1;
      } else {
        st->active = 0;
        return -1;
      }
    }
  }

  st->last_pv = pv;
  return 0;
}

void TL_FromKuPu(float Ku, float Pu, float *Kp, float *Ki, float *Kd)
{
  *Kp = Ku / 2.2f;
  float Ti = 2.2f * Pu;
  float Td = Pu / 6.3f;
  *Ki = *Kp / Ti;
  *Kd = *Kp * Td;
}

// Classic Ziegler-Nichols closed-loop (ultimate-gain) rule, applied to the
// Ku/Pu estimated by the same relay experiment used for TL_FromKuPu.
void ZN_FromKuPu(float Ku, float Pu, float *Kp, float *Ki, float *Kd)
{
  *Kp = 0.6f * Ku;
  float Ti = 0.5f * Pu;
  float Td = 0.125f * Pu;
  *Ki = *Kp / Ti;
  *Kd = *Kp * Td;
}

void PID_FromKuPu(TuneRule rule, float Ku, float Pu, float *Kp, float *Ki, float *Kd)
{
  if (rule == TUNE_RULE_ZN) {
    ZN_FromKuPu(Ku, Pu, Kp, Ki, Kd);
  } else {
    TL_FromKuPu(Ku, Pu, Kp, Ki, Kd);
  }
}

void Send_Tune_Start(void)
{
  const char *msg = "TUNE=START\n";
  CDC_Transmit_FS((uint8_t*)msg, (uint16_t)strlen(msg));
}

void Send_Tune_Ok(float Ku, float Pu, float Kp, float Ki, float Kd)
{
  char msg[128];
  int len = snprintf(msg, sizeof(msg),
                     "TUNE=OK,Ku=%.6f,Pu=%.6f,Kp=%.6f,Ki=%.6f,Kd=%.6f\n",
                     Ku, Pu, Kp, Ki, Kd);
  CDC_Transmit_FS((uint8_t*)msg, (uint16_t)len);
}

void Send_Tune_Err(void)
{
  const char *msg = "TUNE=ERR\n";
  CDC_Transmit_FS((uint8_t*)msg, (uint16_t)strlen(msg));
}

////Example usage (control loop)
//static RelayTuneConfig g_cfg;
//static RelayTuneState  g_tune;
//
//void Control_Init(void)
//{
//  RelayTune_Init(&g_cfg);
//  RelayTune_Start(&g_tune); // only when you receive TUNE=RELAY
//}
//
//void ControlLoop_2ms(float t_sec)
//{
//  float Ku=0, Pu=0;
//  if (g_tune.active) {
//    float u = 0;
//    if (RelayTune_Update(&g_tune, &g_cfg, actual, t_sec, &u, &Ku, &Pu)) {
//      float Kp, Ki, Kd;
//      TL_FromKuPu(Ku, Pu, &Kp, &Ki, &Kd);
//      pid.Kp = Kp; pid.Ki = Ki; pid.Kd = Kd;
//      // optionally send to GUI
//    }
//    control = u;
//    return;
//  }
//  control = PID_Inc_Update(&pid, target, actual);
//}

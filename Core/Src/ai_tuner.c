/*
 * ai_tuner.c
 *
 *  Created on: Aug 31, 2026
 *      Author: Shadi Daana
 */


#include "ai_tuner.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
#include "usbd_cdc_if.h"
#include "pid_nn_wrapper.h"

// Below this, we treat the step as "no real step commanded" - the
// normalized features (fractions of step size) would blow up otherwise.
#define AI_MIN_STEP 1e-3f

void AITune_Init(AITuneConfig *cfg)
{
  cfg->target_pv = 0.0f;
  cfg->timeout_sec = 5.0f;
  cfg->settle_band_pct = 2.0f;
  cfg->settle_hold_sec = 0.5f;
}

void AITune_Start(AITuneState *st, const AITuneConfig *cfg)
{
  (void)cfg;
  memset(st, 0, sizeof(*st));
  st->active = 1;
  st->settle_time = -1.0f;
}

void AITune_Stop(AITuneState *st)
{
  st->active = 0;
}

int AITune_Update(
    AITuneState *st,
    const AITuneConfig *cfg,
    float pv,
    float t_sec,
    float *Kp,
    float *Ki,
    float *Kd)
{
  if (!st->active) return 0;

  // Lazy init on the first tick after Start(): capture the true baseline PV
  // right before the step takes effect.
  if (!st->started) {
    st->started = 1;
    st->t_start = t_sec;
    st->baseline_pv = pv;
    st->last_t = t_sec;
    st->peak_dev = 0.0f;
    st->t_peak = 0.0f;
    st->hit10 = 0;
    st->hit90 = 0;
    st->in_band = 0;
    st->band_enter_t = -1.0f;
    st->settle_time = -1.0f;
    st->sum_abs_err = 0.0f;
    st->sum_sq_err = 0.0f;
    return 0;
  }

  float step_size = cfg->target_pv - st->baseline_pv;
  float dt = t_sec - st->last_t;
  if (dt < 0.0f) dt = 0.0f;
  st->last_t = t_sec;

  if (fabsf(step_size) < AI_MIN_STEP) {
    // Nothing to measure - SP wasn't actually moved from the baseline.
    if ((t_sec - st->t_start) >= cfg->timeout_sec) {
      st->active = 0;
      return -1;
    }
    return 0;
  }

  float err = cfg->target_pv - pv;
  st->sum_abs_err += fabsf(err) * dt;
  st->sum_sq_err += err * err * dt;

  float dir = (step_size > 0.0f) ? 1.0f : -1.0f;
  float dev = (pv - st->baseline_pv) * dir;    // positive = progress toward target
  float frac = dev / fabsf(step_size);          // 0 at baseline, 1 at target

  if (dev > st->peak_dev) {
    st->peak_dev = dev;
    st->t_peak = t_sec - st->t_start;
  }

  if (!st->hit10 && frac >= 0.1f) {
    st->hit10 = 1;
    st->t10 = t_sec - st->t_start;
  }
  if (!st->hit90 && frac >= 0.9f) {
    st->hit90 = 1;
    st->t90 = t_sec - st->t_start;
  }

  float band = fabsf(step_size) * (cfg->settle_band_pct / 100.0f);
  if (fabsf(pv - cfg->target_pv) <= band) {
    if (!st->in_band) {
      st->in_band = 1;
      st->band_enter_t = t_sec;
    }
    if (st->settle_time < 0.0f &&
        (t_sec - st->band_enter_t) >= cfg->settle_hold_sec) {
      st->settle_time = st->band_enter_t - st->t_start;
    }
  } else {
    st->in_band = 0;
    st->band_enter_t = -1.0f;
  }

  float elapsed = t_sec - st->t_start;
  uint8_t settled_confirmed =
      (st->settle_time >= 0.0f) && st->in_band &&
      ((t_sec - st->band_enter_t) >= cfg->settle_hold_sec);

  if (!(settled_confirmed || elapsed >= cfg->timeout_sec)) {
    return 0; // still running
  }

  st->active = 0;

  if (st->settle_time < 0.0f) {
    // Timed out without ever settling inside the band - response data
    // isn't representative, don't feed it to the model.
    return -1;
  }

  float rise_time = st->hit90 ? st->t90 : elapsed;
  float overshoot_pct = 0.0f;
  if (st->peak_dev > fabsf(step_size)) {
    overshoot_pct = (st->peak_dev - fabsf(step_size)) / fabsf(step_size) * 100.0f;
  }
  float settling_time = st->settle_time;
  float sse = fabsf(cfg->target_pv - pv);
  float peak_time = st->t_peak;
  float iae = st->sum_abs_err;
  float ise = st->sum_sq_err;

  float in_raw[7] = { rise_time, overshoot_pct, settling_time, sse,
                       peak_time, iae, ise };
  float out_raw[3];

  if (pid_nn_run_raw(in_raw, out_raw) != 0) {
    return -1;
  }

  float kp = out_raw[0];
  float ti = out_raw[1];
  float td = out_raw[2];

  *Kp = kp;
  *Ki = (ti > 1e-6f) ? (kp / ti) : 0.0f;
  *Kd = kp * td;

  Send_AITune_Ok(rise_time, overshoot_pct, settling_time, sse,
                 peak_time, iae, ise, *Kp, *Ki, *Kd);

  return 1;
}

void Send_AITune_Ok(
    float rise_time, float overshoot_pct, float settling_time, float sse,
    float peak_time, float iae, float ise,
    float Kp, float Ki, float Kd)
{
  char msg[196];
  int len = snprintf(msg, sizeof(msg),
      "TUNE=OK,RiseT=%.4f,OS=%.4f,SettleT=%.4f,SSE=%.4f,PeakT=%.4f,"
      "IAE=%.4f,ISE=%.4f,Kp=%.6f,Ki=%.6f,Kd=%.6f\n",
      rise_time, overshoot_pct, settling_time, sse, peak_time, iae, ise,
      Kp, Ki, Kd);
  if (len > 0) {
    CDC_Transmit_FS((uint8_t*)msg, (uint16_t)len);
  }
}

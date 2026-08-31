/*
 * ai_tuner.h
 *
 *  Created on: Aug 31, 2026
 *      Author: Shadi Daana
 */

/*
 * Closed-loop step-response tuner. Unlike the relay tuner, this does NOT
 * bypass the running PID: it steps the setpoint (via the existing
 * ResponseCmd/RESP_STEP mechanism), lets the *current* PID gains drive the
 * response, and measures 7 performance features from that response
 * (rise time, overshoot, settling time, steady-state error, peak time,
 * IAE, ISE). Those features are fed to the on-device NN
 * (pid_nn_run_raw, see pid_nn_wrapper.c) which predicts new Kp/Ti/Td.
 */

#ifndef INC_AI_TUNER_H_
#define INC_AI_TUNER_H_

#include <stdint.h>

typedef struct {
  float target_pv;        // setpoint to step to for this test
  float timeout_sec;      // safety cutoff if the response never settles
  float settle_band_pct;  // must stay within this % of the step size around target_pv
  float settle_hold_sec;  // must remain inside the band this long to count as "settled"
} AITuneConfig;

typedef struct {
  uint8_t active;
  uint8_t started;   // lazy-init flag: baseline/t_start captured on first Update() call

  float t_start;
  float baseline_pv;

  float peak_dev;    // largest signed deviation from baseline, in the step direction
  float t_peak;

  uint8_t hit10;
  float t10;
  uint8_t hit90;
  float t90;

  uint8_t in_band;
  float band_enter_t;
  float settle_time; // -1 until determined

  float sum_abs_err;  // IAE accumulator
  float sum_sq_err;   // ISE accumulator
  float last_t;
} AITuneState;

void AITune_Init(AITuneConfig *cfg);
void AITune_Start(AITuneState *st, const AITuneConfig *cfg);
void AITune_Stop(AITuneState *st);

// Call every control tick while st->active. Returns:
//   0  - still running
//   1  - test complete, new gains computed successfully (*Kp/*Ki/*Kd valid,
//        Send_AITune_Ok() already transmitted)
//  -1  - test complete but failed (no real step commanded, never settled
//        before timeout, or the NN model returned an error)
int AITune_Update(
    AITuneState *st,
    const AITuneConfig *cfg,
    float pv,
    float t_sec,
    float *Kp,
    float *Ki,
    float *Kd);

void Send_AITune_Ok(
    float rise_time, float overshoot_pct, float settling_time, float sse,
    float peak_time, float iae, float ise,
    float Kp, float Ki, float Kd);

#endif /* INC_AI_TUNER_H_ */

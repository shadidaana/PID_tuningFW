/*
 * relay_tuner.h
 *
 *  Created on: Feb 16, 2026
 *      Author: Shadi Daana
 */

#ifndef INC_RELAY_TUNER_H_
#define INC_RELAY_TUNER_H_

#include <stdint.h>

// Selects which formula is used to convert the relay-test results
// (Ku, Pu) into PID gains. The relay experiment itself (RelayTune_Update)
// is identical for both rules; only the Ku/Pu -> Kp/Ki/Kd conversion differs.
typedef enum {
  TUNE_RULE_TL = 0,  // Tyreus-Luyben
  TUNE_RULE_ZN = 1   // Ziegler-Nichols (closed-loop / ultimate-gain)
} TuneRule;

typedef struct {
  float d_pct;      // relay amplitude in % of FS (default 7)
  float h_pct;      // hysteresis in % of PV range (default 1)
  float fs_pct;     // full scale output in % (default 100)
  float pv_min;     // PV minimum (deg or rpm)
  float pv_max;     // PV maximum
  float setpoint;   // fixed setpoint for tune
  uint8_t cycles;   // number of full cycles to measure (default 6)
  TuneRule rule;     // which formula to apply to Ku/Pu once the test completes
} RelayTuneConfig;

typedef struct {
  uint8_t active;
  uint8_t phase;
  uint8_t half_cycles;
  float last_pv;
  float last_cross_time;
  float last_high_peak;
  float last_low_peak;
  float sum_period;
  float sum_amp;
} RelayTuneState;

void RelayTune_Init(RelayTuneConfig *cfg);
void RelayTune_Start(RelayTuneState *st);
void RelayTune_Stop(RelayTuneState *st);
void Send_Tune_Start(void);
void Send_Tune_Ok(float Ku, float Pu, float Kp, float Ki, float Kd);
void Send_Tune_Err(void);

// Returns 1 when tuning is complete (Ku/Pu valid), else 0.
int RelayTune_Update(
    RelayTuneState *st,
    const RelayTuneConfig *cfg,
    float pv,
    float t_sec,
    float *u_out,
    float *Ku,
    float *Pu);

void TL_FromKuPu(float Ku, float Pu, float *Kp, float *Ki, float *Kd);
void ZN_FromKuPu(float Ku, float Pu, float *Kp, float *Ki, float *Kd);

// Dispatches to TL_FromKuPu or ZN_FromKuPu based on rule.
void PID_FromKuPu(TuneRule rule, float Ku, float Pu, float *Kp, float *Ki, float *Kd);



#endif /* INC_RELAY_TUNER_H_ */

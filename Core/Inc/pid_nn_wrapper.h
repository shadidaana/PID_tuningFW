/*
 * pid_nn_wrapper.h
 *
 *  Created on: Feb 23, 2026
 *      Author: Shadi Daana
 */

#ifndef INC_PID_NN_WRAPPER_H_
#define INC_PID_NN_WRAPPER_H_

#ifdef __cplusplus
extern "C" {
#endif


// Initialize the CubeAI network. Returns 0 on success.
int pid_nn_init(void);

// Run one inference.
// in_raw: 7 raw feature values in order:
//   rise_time, overshoot, settling_time, sse, peak_time, iae, ise
// out_raw: 3 denormalized outputs in order: kp, ti, td
// Returns 0 on success.
int pid_nn_run_raw(const float in_raw[7], float out_raw[3]);

// Normalize input only (optional utility)
void pid_nn_normalize_inputs(const float in_raw[7], float in_norm[7]);

// Denormalize output only (optional utility)
void pid_nn_denormalize_outputs(const float out_norm[3], float out_raw[3]);

#ifdef __cplusplus
}
#endif


#endif /* INC_PID_NN_WRAPPER_H_ */

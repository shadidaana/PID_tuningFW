#include "pid_nn_wrapper.h"

#include <string.h>

#include "pid_nn.h"
#include "pid_nn_data.h"
#include "pid_nn_data_params.h"

static ai_handle pid_nn = AI_HANDLE_NULL;
static AI_ALIGNED(4) uint8_t activations[AI_PID_NN_DATA_ACTIVATIONS_SIZE];

// Feature ranges
static const float fmins[7] = {0.05f, 0.0f, 0.1f, 0.0f, 0.05f, 0.0f, 0.0f};
static const float fmaxs[7] = {1.0f, 40.0f, 2.0f, 10.0f, 1.0f, 5.0f, 10.0f};

// Target ranges
static const float tmins[3] = {0.036410496f, 0.046990153f, 0.0f};
static const float tmaxs[3] = {2.501356362f, 15.93132684f, 0.210212086f};

static float clamp01(float x) {
    if (x < 0.0f) return 0.0f;
    if (x > 1.0f) return 1.0f;
    return x;
}

void pid_nn_normalize_inputs(const float in_raw[7], float in_norm[7]) {
    for (int i = 0; i < 7; ++i) {
        float denom = (fmaxs[i] - fmins[i]);
        if (denom < 1e-12f) denom = 1e-12f;
        in_norm[i] = clamp01((in_raw[i] - fmins[i]) / denom);
    }
}

void pid_nn_denormalize_outputs(const float out_norm[3], float out_raw[3]) {
    for (int i = 0; i < 3; ++i) {
        out_raw[i] = out_norm[i] * (tmaxs[i] - tmins[i]) + tmins[i];
    }
}

int pid_nn_init(void) {
    ai_error err;

    err = ai_pid_nn_create(&pid_nn, AI_PID_NN_DATA_CONFIG);
    if (err.type != AI_ERROR_NONE) return -1;

    // CubeAI 10.x uses ai_network_params*
#if defined(AI_PID_NN_DATA_PARAMS)
    ai_network_params params = AI_PID_NN_DATA_PARAMS;
    params.activations = activations;
    if (!ai_pid_nn_init(pid_nn, &params)) return -2;
#elif defined(ai_pid_nn_data_params_get)
    ai_network_params params;
    if (!ai_pid_nn_data_params_get(&params)) return -2;
    params.activations = activations;
    if (!ai_pid_nn_init(pid_nn, &params)) return -2;
#else
    // Fallback: no params helpers generated; pass config (may be NULL)
    if (!ai_pid_nn_init(pid_nn, AI_PID_NN_DATA_CONFIG)) return -2;
#endif
    return 0;
}

int pid_nn_run_raw(const float in_raw[7], float out_raw[3]) {
    float in_norm[7];
    float out_norm[3];

    pid_nn_normalize_inputs(in_raw, in_norm);

    // Get input/output buffer descriptors from the network instance
    ai_buffer* ai_input = ai_pid_nn_inputs_get(pid_nn, NULL);
    ai_buffer* ai_output = ai_pid_nn_outputs_get(pid_nn, NULL);

    ai_input[0].data = (ai_handle)in_norm;
    ai_output[0].data = (ai_handle)out_norm;

    if (ai_pid_nn_run(pid_nn, ai_input, ai_output) != 1) return -3;

    pid_nn_denormalize_outputs(out_norm, out_raw);
    return 0;
}

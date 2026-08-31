/*
 * cdc_cmd_parser.c
 *
 *  Created on: Feb 10, 2026
 *      Author: Shadi Daana
 */

#include "cdc_cmd_parser.h"
#include "usbd_cdc_if.h"
#include <string.h>
#include <stdio.h>

#include "relay_tuner.h"
#include "ai_tuner.h"
#include <math.h>

#define TWO_PI 6.28318530718f


static char rx_line_buf[128];
static uint16_t rx_line_len = 0;
static CdcCmdStatus last_status = CDC_CMD_OK;
volatile uint8_t g_pid_update_pending;

volatile uint8_t g_estop = 0;
volatile TuneStatus g_tune_status = TUNE_STATUS_NONE;


RelayTuneConfig g_tune_cfg;
RelayTuneState  g_tune;

AITuneConfig g_ai_cfg;
AITuneState  g_ai_tune;

// Internal sequence counter for the synthetic STEP command TUNE=AI issues
// itself (kept far away from the small SEQ values the GUI's response
// commands normally use, to avoid ever colliding with a real one).
static uint32_t s_ai_internal_seq = 0xF0000000u;



void ESTOP_Set(void)   {
	g_estop = 1;
}

void ESTOP_Clear(void) {
	g_estop = 0;
}

static uint32_t ParseSeq(const char *line)
{
  const char *p = strstr(line, "SEQ=");
  if (!p) return 0;
  uint32_t seq = 0;
  if (sscanf(p, "SEQ=%lu", &seq) == 1) return seq;
  return 0;
}


static CdcCmdStatus Process_Line(CdcCmdState *state, const char *line)
{
  float a = 0, b = 0, c = 0, t = 0;

  if (strncmp(line, "P=", 2) == 0) {
    float p = 0, i = 0, d = 0;
    if (sscanf(line, "P=%f,I=%f,D=%f", &p, &i, &d) == 3) {
      state->pid_p = p;
      state->pid_i = i;
      state->pid_d = d;
      g_pid_update_pending =1;
      return CDC_CMD_OK;
    }
    return CDC_CMD_ERR;
  }

  if (strncmp(line, "TS=", 3) == 0) {
    float ts = 0;
    if (sscanf(line, "TS=%f", &ts) == 1) {
      // store if you want sample time in seconds/ms
      return CDC_CMD_OK;
    }
    return CDC_CMD_ERR;
  }

  if (strncmp(line, "SETPOINT=", 9) == 0) {
	  ESTOP_Clear();
	  uint32_t seq = ParseSeq(line);
    // SETPOINT=value or SETPOINT=value,time
	  if (sscanf(line, "SETPOINT=%f,%f,SEQ=%*u", &a, &t) == 2) {
	    state->resp.type = RESP_SETPOINT;
	    state->resp.a = a;
	    state->resp.time = t;
	    state->resp.seq = seq;
	    state->setpoint = a;
	    return CDC_CMD_OK;
	  }

    if (sscanf(line, "SETPOINT=%f,SEQ=%*u", &a) == 1) {
      state->resp.type = RESP_SETPOINT;
      state->resp.a = a;
      state->resp.time = 0.0f;
      state->resp.seq = seq;
      state->setpoint = a;
      return CDC_CMD_OK;
    }
    return CDC_CMD_ERR;
  }

  if (strncmp(line, "STEP=", 5) == 0) {
    ESTOP_Clear();
    uint32_t seq = ParseSeq(line);
    if (sscanf(line, "STEP=%f,%f,SEQ=%*u", &a, &t) == 2) {
      state->resp.type = RESP_STEP;
      state->resp.a = a;
      state->resp.time = t;
      state->resp.seq = seq;
      return CDC_CMD_OK;
    }
    return CDC_CMD_ERR;
  }



  if (strncmp(line, "RAMP=", 5) == 0) {
	  ESTOP_Clear();
	  uint32_t seq = ParseSeq(line);
    if (sscanf(line, "RAMP=%f,%f,SEQ=%*u", &a, &t) == 2) {
      state->resp.type = RESP_RAMP;
      state->resp.a = a;
      state->resp.time = t;
      state->resp.seq = seq;
      return CDC_CMD_OK;
    }
    return CDC_CMD_ERR;
  }

  if (strncmp(line, "ACCEL=", 6) == 0) {
	  ESTOP_Clear();
	  uint32_t seq = ParseSeq(line);
    if (sscanf(line, "ACCEL=%f,%f,SEQ=%*u", &a, &t) == 2) {
      state->resp.type = RESP_ACCEL;
      state->resp.a = a;
      state->resp.time = t;
      state->resp.seq = seq;
      return CDC_CMD_OK;
    }
    return CDC_CMD_ERR;
  }

  if (strncmp(line, "SINE=", 5) == 0) {
	  ESTOP_Clear();
    uint32_t seq = ParseSeq(line);
    if (sscanf(line, "SINE=%f,%f,%f,%f,SEQ=%*u", &a, &b, &c, &t) == 4) {
      state->resp.type = RESP_SINE;
      state->resp.a = a;
      state->resp.b = b;
      state->resp.c = c;
      state->resp.time = t;
      state->resp.seq = seq;
      return CDC_CMD_OK;
    }
    return CDC_CMD_ERR;
  }

  if (strcmp(line, "GETPID") == 0) {
    Send_PID_Response(state);
    return CDC_CMD_OK;
  }

  if (strcmp(line, "ESTOP") == 0) {
      ESTOP_Set();
      return CDC_CMD_OK;
  }

  if (strncmp(line, "TUNE=RELAY", 10) == 0) {
    if (g_ai_tune.active) {
      // AI-tuner step response already owns the setpoint/loop; refuse.
      return CDC_CMD_ERR;
    }

    float sp, fs, d, h, pvmin, pvmax;
    int cyc;
    char rule_str[8] = {0};
    TuneRule rule = TUNE_RULE_TL;
    int parsed = 0;

    // Preferred format: TUNE=RELAY,METHOD=ZN,SP=...,FS=...,...
    if (sscanf(line,
               "TUNE=RELAY,METHOD=%7[^,],SP=%f,FS=%f,D=%f,H=%f,CYC=%d,PV_MIN=%f,PV_MAX=%f",
               rule_str, &sp, &fs, &d, &h, &cyc, &pvmin, &pvmax) == 8) {
      rule = (strcmp(rule_str, "ZN") == 0) ? TUNE_RULE_ZN : TUNE_RULE_TL;
      parsed = 1;
    }
    // Legacy format (no METHOD field): TUNE=RELAY,SP=...,FS=...,... -> defaults to TL
    else if (sscanf(line,
               "TUNE=RELAY,SP=%f,FS=%f,D=%f,H=%f,CYC=%d,PV_MIN=%f,PV_MAX=%f",
               &sp, &fs, &d, &h, &cyc, &pvmin, &pvmax) == 7) {
      rule = TUNE_RULE_TL;
      parsed = 1;
    }

    if (parsed) {
      g_tune_cfg.setpoint = sp;
      g_tune_cfg.fs_pct = fs;
      g_tune_cfg.d_pct = d;
      g_tune_cfg.h_pct = h;
      g_tune_cfg.cycles = (uint8_t)cyc;
      g_tune_cfg.pv_min = pvmin;
      g_tune_cfg.pv_max = pvmax;
      g_tune_cfg.rule = rule;

      RelayTune_Start(&g_tune);
      g_tune_status = TUNE_STATUS_START;
      return CDC_CMD_OK;
    }
    return CDC_CMD_ERR;
  }

  if (strncmp(line, "TUNE=AI", 7) == 0) {
    extern uint8_t g_ai_nn_ready;
    if (!g_ai_nn_ready) {
      // pid_nn_init() failed (or was never reached) at startup - every
      // pid_nn_run_raw() call would fail too, so fail fast here instead
      // of running a full step test for nothing.
      return CDC_CMD_ERR;
    }
    if (g_tune.active) {
      // Relay experiment already owns the loop; refuse rather than fight it.
      return CDC_CMD_ERR;
    }

    float sp, timeout, band, hold;
    int got_full = (sscanf(line, "TUNE=AI,SP=%f,TIMEOUT=%f,BAND=%f,HOLD=%f",
                            &sp, &timeout, &band, &hold) == 4);

    if (!got_full) {
      // Allow a bare SP=, falling back to the last-used (or default) knobs.
      if (sscanf(line, "TUNE=AI,SP=%f", &sp) != 1) {
        return CDC_CMD_ERR;
      }
      timeout = g_ai_cfg.timeout_sec;
      band = g_ai_cfg.settle_band_pct;
      hold = g_ai_cfg.settle_hold_sec;
    }

    ESTOP_Clear();

    g_ai_cfg.target_pv = sp;
    g_ai_cfg.timeout_sec = timeout;
    g_ai_cfg.settle_band_pct = band;
    g_ai_cfg.settle_hold_sec = hold;

    // Drive the setpoint to SP via the existing response generator, exactly
    // like a STEP= command would, so the current PID gains produce a real
    // closed-loop step response for AITune_Update() to measure.
    state->resp.type = RESP_STEP;
    state->resp.a = sp;
    state->resp.time = 0.0f;
    state->resp.seq = ++s_ai_internal_seq;

    AITune_Start(&g_ai_tune, &g_ai_cfg);
    g_tune_status = TUNE_STATUS_START;
    return CDC_CMD_OK;
  }

  if (strcmp(line, "TUNE=STOP") == 0) {
    RelayTune_Stop(&g_tune);
    AITune_Stop(&g_ai_tune);
    return CDC_CMD_OK;
  }

  return CDC_CMD_ERR;
}






void CDC_CmdParser_Init(CdcCmdState *state)
{
  if (!state) return;
  state->pid_p = 1.2f;
  state->pid_i = 0.5f;
  state->pid_d = 0.01f;
  state->setpoint = 0.0f;
  state->rate_hz = 50;
  rx_line_len = 0;
  last_status = CDC_CMD_OK;
}

CdcCmdStatus CDC_CmdParser_ProcessBytes(CdcCmdState *state,
                                        const uint8_t *buf,
                                        uint32_t len)
{
  if (!state || !buf || len == 0) {
    return CDC_CMD_ERR;
  }

  for (uint32_t i = 0; i < len; i++) {
    char c = (char)buf[i];

    if (c == '\r') {
      continue;
    }

    if (c == '\n') {
      rx_line_buf[rx_line_len] = '\0';
      last_status = Process_Line(state, rx_line_buf);
      rx_line_len = 0;
    } else {
      if (rx_line_len < (sizeof(rx_line_buf) - 1)) {
        rx_line_buf[rx_line_len++] = c;
      } else {
        rx_line_len = 0;
        last_status = CDC_CMD_ERR;
      }
    }
  }

  return last_status;
}



static void Send_PID_Response(const CdcCmdState *state)
{
  char msg[64];
  int len = snprintf(msg, sizeof(msg), "PID=P=%.4f,I=%.4f,D=%.4f\n",
                     state->pid_p, state->pid_i, state->pid_d);
  if (len > 0) {
    CDC_Transmit_FS((uint8_t *)msg, (uint16_t)len);
  }
}




void Response_Init(ResponseState *st)
{
  st->cmd.type = RESP_NONE;
  st->cmd.a = 0;
  st->cmd.b = 0;
  st->cmd.c = 0;
  st->cmd.time = 0;
  st->elapsed = 0;
  st->ramp_value = 0;
  st->ramp_rate = 0;
}

void Response_Start(ResponseState *st, const ResponseCmd *cmd)
{
  st->cmd = *cmd;
  st->elapsed = 0;
  st->ramp_value = 0;
  st->ramp_rate = cmd->a; // ramp slope
}

float Response_Update(ResponseState *st, float Ts)
{
  float out = 0.0f;

  if (st->cmd.type == RESP_NONE) {
    return 0.0f;
  }

  // timeout
  if (st->cmd.time > 0.0f && st->elapsed >= st->cmd.time) {
    st->cmd.type = RESP_NONE;
    return 0.0f;
  }

  switch (st->cmd.type) {
    case RESP_SETPOINT:
      out = st->cmd.a;
      break;

    case RESP_STEP:
      out = st->cmd.a;
      break;

    case RESP_RAMP:
      st->ramp_value += st->ramp_rate * Ts;
      out = st->ramp_value;
      break;

    case RESP_ACCEL:
      // Treat cmd.a as constant acceleration (units per s^2)
      st->ramp_rate += st->cmd.a * Ts;  // velocity += a*dt
      st->ramp_value += st->ramp_rate * Ts; // position += v*dt
      out = st->ramp_value;
      break;

    case RESP_SINE: {
      float amp = st->cmd.a;
      float freq = st->cmd.b;
      float offset = st->cmd.c;
      out = offset + amp * sin(TWO_PI * freq * st->elapsed);
      break;
    }

    default:
      out = 0.0f;
      break;
  }

  st->elapsed += Ts;
  return out;
}

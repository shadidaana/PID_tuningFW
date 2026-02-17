/*
 * cdc_cmd_parser.h
 *
 *  Created on: Feb 10, 2026
 *      Author: Shadi Daana
 */

#ifndef INC_CDC_CMD_PARSER_H_
#define INC_CDC_CMD_PARSER_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
  CDC_CMD_OK = 0,
  CDC_CMD_ERR = 1
} CdcCmdStatus;




typedef enum {
  RESP_NONE = 0,
  RESP_SETPOINT,
  RESP_STEP,
  RESP_RAMP,
  RESP_ACCEL,
  RESP_SINE
} ResponseType;

typedef struct {
  ResponseType type;
  float a;    // setpoint, step amp, ramp slope, accel value, sine amp
  float b;    // sine freq
  float c;    // sine offset
  float time; // duration (seconds), 0 if not provided
  uint32_t seq;
} ResponseCmd;

typedef struct {
  float pid_p;
  float pid_i;
  float pid_d;
  float setpoint;
  uint16_t rate_hz;
  ResponseCmd resp;
} CdcCmdState;


typedef struct {
  ResponseCmd cmd;
  float elapsed;
  float ramp_value;
  float ramp_rate;
} ResponseState;

typedef enum { TUNE_STATUS_NONE, TUNE_STATUS_START, TUNE_STATUS_OK, TUNE_STATUS_ERR } TuneStatus;


void ESTOP_Set(void) ;
void ESTOP_Clear(void);
static uint32_t ParseSeq(const char *line);

void CDC_CmdParser_Init(CdcCmdState *state);
CdcCmdStatus CDC_CmdParser_ProcessBytes(CdcCmdState *state,
                                        const uint8_t *buf,
                                        uint32_t len);

const CdcCmdState *CDC_CmdParser_GetState(void);
void CDC_CmdParser_CopyState(CdcCmdState *out);


static void Send_PID_Response(const CdcCmdState *state);



void Response_Init(ResponseState *st);
void Response_Start(ResponseState *st, const ResponseCmd *cmd);
float Response_Update(ResponseState *st, float Ts);



#ifdef __cplusplus
}
#endif


#endif /* INC_CDC_CMD_PARSER_H_ */

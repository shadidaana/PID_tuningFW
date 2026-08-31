/**
  ******************************************************************************
  * @file    pid_nn_data_params.h
  * @author  AST Embedded Analytics Research Platform
  * @date    2026-02-23T22:38:01+0200
  * @brief   AI Tool Automatic Code Generator for Embedded NN computing
  ******************************************************************************
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  ******************************************************************************
  */

#ifndef PID_NN_DATA_PARAMS_H
#define PID_NN_DATA_PARAMS_H

#include "ai_platform.h"

/*
#define AI_PID_NN_DATA_WEIGHTS_PARAMS \
  (AI_HANDLE_PTR(&ai_pid_nn_data_weights_params[1]))
*/

#define AI_PID_NN_DATA_CONFIG               (NULL)


#define AI_PID_NN_DATA_ACTIVATIONS_SIZES \
  { 728, }
#define AI_PID_NN_DATA_ACTIVATIONS_SIZE     (728)
#define AI_PID_NN_DATA_ACTIVATIONS_COUNT    (1)
#define AI_PID_NN_DATA_ACTIVATION_1_SIZE    (728)



#define AI_PID_NN_DATA_WEIGHTS_SIZES \
  { 1988, }
#define AI_PID_NN_DATA_WEIGHTS_SIZE         (1988)
#define AI_PID_NN_DATA_WEIGHTS_COUNT        (1)
#define AI_PID_NN_DATA_WEIGHT_1_SIZE        (1988)



#define AI_PID_NN_DATA_ACTIVATIONS_TABLE_GET() \
  (&g_pid_nn_activations_table[1])

extern ai_handle g_pid_nn_activations_table[1 + 2];



#define AI_PID_NN_DATA_WEIGHTS_TABLE_GET() \
  (&g_pid_nn_weights_table[1])

extern ai_handle g_pid_nn_weights_table[1 + 2];


#endif    /* PID_NN_DATA_PARAMS_H */

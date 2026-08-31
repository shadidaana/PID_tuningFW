/**
  ******************************************************************************
  * @file    pid_nn_data_params.c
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

#include "pid_nn_data_params.h"


/**  Activations Section  ****************************************************/
ai_handle g_pid_nn_activations_table[1 + 2] = {
  AI_HANDLE_PTR(AI_MAGIC_MARKER),
  AI_HANDLE_PTR(NULL),
  AI_HANDLE_PTR(AI_MAGIC_MARKER),
};




/**  Weights Section  ********************************************************/
AI_ALIGNED(32)
const ai_u64 s_pid_nn_weights_array_u64[249] = {
  0x8719b98130c1a237U, 0xbe025b3f9bc33181U, 0xf66af3d59ddc407fU, 0xcd48462fc48169e0U,
  0xb7e27f04e781dd3aU, 0xa8813a4313ffacd4U, 0xdcdc82c00e207fc2U, 0x35f97f42e757b711U,
  0x4efd5d614a7ff312U, 0xd4607f7f295234e9U, 0xfc7f3e084264faU, 0xfc6fab5c8149d826U,
  0x7f227f071d4b786bU, 0x5745178162f9c204U, 0x7f6747b65a4e6d7fU, 0x981e3b62c4528e0U,
  0x20f39cbd6fb6b9b2U, 0x66ac8191d2e88105U, 0xc6b881f8baca5fe5U, 0x4a0e11747f581511U,
  0xa87f8ef7ea308a52U, 0xb2c013d81e6d62bU, 0x735c7f76d40150e5U, 0x82d8181a50cb32aU,
  0xd8ac750abb9add11U, 0xec222352cf852281U, 0xbb27810ccdf581dcU, 0x817cbf67067145efU,
  0xc7a735251e7f26b3U, 0x2f87f6755c7f4904U, 0x92ad90b2667cb181U, 0x36eb8102d2ccf081U,
  0x5afc5414fb08ed4aU, 0xd4c865566f811e7fU, 0xa0b581fe6452916aU, 0xb7c496ca0f815157U,
  0xc681a538812f010aU, 0x34c831dbfe2c1344U, 0xcb816c5bd47f5d5eU, 0x621fa029f51dbb9bU,
  0x794c1f9811f81f1U, 0xd07f47e039cb5526U, 0x15180e96588126beU, 0x7fd17f60544c034aU,
  0x7f49184f3149203fU, 0x838b2181e11ddec5U, 0x632eb3cf01e57ab1U, 0x5855947f483981d7U,
  0x4d497f6a262ccfebU, 0xc5e9fe9ed3fe0481U, 0xfea7c865631a7f59U, 0x2181e8fbd781bf42U,
  0x81013237c362dce2U, 0x8ab00834819c5a48U, 0x81f9728b1f869e28U, 0x3acd5a24d87fabb3U,
  0xffffeb8000000000U, 0x66c800003a4fU, 0x697dfffffd2dU, 0xffffe1e9ffffd307U,
  0xfffffa74ffffd8d9U, 0xfffff172000019afU, 0xffffe0cb00003471U, 0x3557ffffe39fU,
  0x248300003b63U, 0x292600000000U, 0x0U, 0xfffff5f900003194U,
  0xffffe64afffff175U, 0x62800006893U, 0x3f4dffffefa6U, 0x1037a0000038fU,
  0x2b4800005977U, 0xfffffc12U, 0xfcc00001404U, 0x137c0000486eU,
  0xfffff8a800000000U, 0x3bd500003f00U, 0x35f2fffff8daU, 0xffffef6d00000000U,
  0xffffdf8c00000000U, 0x4cc900002b0dU, 0xfffff13f00000000U, 0xffffc755000033d3U,
  0x2c1b00004ee9U, 0xfffff44ffffff8c2U, 0xffffde5c000053deU, 0xffffec5800000000U,
  0xeff62aed4c42e425U, 0x31d7a755ea13dbc5U, 0xe0261a062ec70743U, 0x63b956d40b3cefddU,
  0xf910147f21174c3fU, 0xe30e3aee2723d1c4U, 0x9a3f0739221ab432U, 0xfd1ed654d7fe313bU,
  0xb94b0d9b25f4c0cU, 0x8e7f2ff1f9c33724U, 0x1093bcff5ff0cad6U, 0xac9a178d7b3b468cU,
  0xd7928561c0375fd4U, 0xcd5d7442ddb42ea4U, 0x8b9c839fe005c399U, 0x65eec2ca3968d8e0U,
  0x2f20586dd3f81cdU, 0x3ba876cb006b250fU, 0xf4ab513b0ca98edfU, 0xa691bdf8e57a15ccU,
  0x721307e3219ed924U, 0x8f2c4aca42094d04U, 0xdefea34a96067240U, 0x81eb1cf046ce868eU,
  0x6d1069183469c565U, 0xe5186ce552d3888dU, 0xcd0a853bc4641470U, 0xf2cbceb0b6d70018U,
  0xf77c697c57cacc0aU, 0x3993df63e9fb58caU, 0x30badc3ba78481b4U, 0x4495e9eea795d5d0U,
  0x12f60038f068165aU, 0xf44fd711c8290e16U, 0x56ce55c64e4f5e5fU, 0x7f017252f6e752cfU,
  0x52645dea5afcf8caU, 0xc4fdc14539f2c835U, 0x1240ac50555df837U, 0xf51163b52526b2eU,
  0x6fbc01a4a153368fU, 0x391745d786d61982U, 0x85826b7f98a92f15U, 0xcad64cf66e2ad22U,
  0x2e14fc22e6daa98U, 0xb82cff0140beec89U, 0xc4847d40189749f5U, 0x7f1b1494e6717c65U,
  0xc16cc68546e2a5ceU, 0x89df8ed5ba690bffU, 0x824a48b0512fb45fU, 0x758a31aec6e8947eU,
  0x54fe5c421201ff02U, 0xeffc914cc43b7743U, 0xeb81ca58149a0e16U, 0xf7a3a8cffee99c39U,
  0x1b2bfe20ec3afbd6U, 0xebe06c44c50adaebU, 0xfe291c21f8f8d4f9U, 0x7fcce8c9da4b42a8U,
  0xbe2732f749e25c20U, 0x1a2be600cfdb37d2U, 0x2f0f1d30244269e2U, 0xbaf019e226493b9aU,
  0x6ec14be8af5bf062U, 0x87f7a9fdd02047a7U, 0x94ff0edfe78aa6ffU, 0x679f760abebb18aU,
  0x611193f04645f592U, 0x685d70eb25133122U, 0x2166b9112f1e08cbU, 0x94ccfcd5268b8136U,
  0x1a92824f941f3b27U, 0x262059f85418c483U, 0xb4e7e786c0e4846aU, 0x6727ae2f79b2b4b5U,
  0xe1fec4d33b104c39U, 0x43e7783514101e18U, 0xdfb8dce2abf1812eU, 0x63bae0a7cfad3d51U,
  0x54cd932ccb98227fU, 0xe235416313bde4a2U, 0x6448940dfd7dd193U, 0x2ce686d61ee3bddaU,
  0xfcfc242c96c95a0dU, 0x4f04cbbb72673abaU, 0xe19a1fdc5bb0c65cU, 0xb1a8a696ed373cc9U,
  0x3f1eecdecda1f13U, 0xdd115e1e32321df5U, 0xd608f8d5eb102518U, 0xf6fcabd4edc6157fU,
  0xe2ec00de1c0f2ce0U, 0xf2e8d7ea0ee60710U, 0x330a23d8f7e449deU, 0xf116eadcf41609f5U,
  0x13d8250fcb28aff1U, 0x17697ff25e5a704bU, 0x3444180328f21729U, 0x63fc4a4afded5bcfU,
  0x63351c5a0ffa3e3dU, 0x44260fb518c222baU, 0xf5de0e1e3c21ea4bU, 0x290b2e410fdd0b42U,
  0x2ec2da0dcaebdf09U, 0x3312362d04260b23U, 0xf73ee32ba9111b08U, 0xfa53cfd48818490eU,
  0xdee1c912ef81826U, 0x3f2f81141ec42ed3U, 0x17181916fc1f3fd7U, 0xf70a1a38f584fd90U,
  0xb48c57ed56c20595U, 0x2c4b2d813a5426faU, 0xe30492cb5ef221ffU, 0x2358d69e0931ac48U,
  0xe7e99aad1340d6cdU, 0xa5309ede9f511ed6U, 0x33c5380805d0ccdcU, 0x4afce300e1373419U,
  0xf4dc4b1cf645e43aU, 0xdcb873ecd1fbf26U, 0xf42b38387fff43fcU, 0x1afef8d80028d3f7U,
  0x505e633f10ee838U, 0xed117eee0d0e1fefU, 0xbf2afac6402519e2U, 0xbdfdd016ca29fa7cU,
  0x196aU, 0x0U, 0xc12U, 0xfffffe3a00000000U,
  0xfffffc04fffff901U, 0xfffffb1cfffffa3fU, 0xfffff199000012f5U, 0x13cbfffff73dU,
  0xe391e6f46e4198a7U, 0x959e10267f1638a1U, 0x1005d835fdf72117U, 0x14fc16ee7f212538U,
  0x47bef17558d2b17fU, 0x322197dfc6ae21fbU, 0x3fe4de1b0d25c7f1U, 0xac497f47453e21baU,
  0xf60490ba92f59763U, 0x1cb4a04a7f4dbdcbU, 0x5e263a91cf7fed81U, 0xd8300b7bfe2d424U,
  0xfb54371a574e797fU, 0x2b64a652925a151U, 0x81b4ac6211a564eaU, 0x956c669537c967a1U,
  0x517fffffa27U, 0xfffffccb000004deU, 0x9beU, 0xfffffd1f0000090fU,
  0x3c8dec811a769aefU, 0xa0cd40946395fe7fU, 0xcb81d5ed3e41b99bU, 0xfffffd2dfffffb08U,
  0xfffffcc7U,
};


ai_handle g_pid_nn_weights_table[1 + 2] = {
  AI_HANDLE_PTR(AI_MAGIC_MARKER),
  AI_HANDLE_PTR(s_pid_nn_weights_array_u64),
  AI_HANDLE_PTR(AI_MAGIC_MARKER),
};


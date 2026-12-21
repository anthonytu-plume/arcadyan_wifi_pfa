/*
   Copyright (c) 2025 Broadcom
   All Rights Reserved

    <:label-BRCM:2025:DUAL/GPL:standard

    Unless you and Broadcom execute a separate written software license
    agreement governing use of this software, this software is licensed
    to you under the terms of the GNU General Public License version 2
    (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
    with the following added to such license:

       As a special exception, the copyright holders of this software give
       you permission to link this software with independent modules, and
       to copy and distribute the resulting executable under terms of your
       choice, provided that you also meet, for each linked independent
       module, the terms and conditions of the license of that module.
       An independent module is a module which is not derived from this
       software.  The special exception does not apply to any modifications
       of the software.

    Not withstanding the above, under no circumstances may you combine
    this software in any way with any other Broadcom software provided
    under a license other than the GPL, without Broadcom's express prior
    written consent.

:>
*/



/* This is an automated file. Do not edit its contents. */


#include "rdd_runner_tasks_auto.h"


char *image_task_names[14][16] = {
	{"", "", "", "", "", "", "", "", "IMAGE_0_PROCESSING0", "IMAGE_0_PROCESSING1", "IMAGE_0_PROCESSING2", "IMAGE_0_PROCESSING3", "IMAGE_0_PROCESSING4", "IMAGE_0_PROCESSING5", "IMAGE_0_PROCESSING6", "IMAGE_0_PROCESSING7"},
	{"", "", "", "", "", "", "", "", "IMAGE_1_PROCESSING0", "IMAGE_1_PROCESSING1", "IMAGE_1_PROCESSING2", "IMAGE_1_PROCESSING3", "IMAGE_1_PROCESSING4", "IMAGE_1_PROCESSING5", "IMAGE_1_PROCESSING6", "IMAGE_1_PROCESSING7"},
	{"IMAGE_2_GENERAL_TIMER", "IMAGE_2_CPU_RX_CSO", "IMAGE_2_CPU_RX", "", "", "", "", "", "IMAGE_2_PROCESSING0", "IMAGE_2_PROCESSING1", "IMAGE_2_PROCESSING2", "IMAGE_2_PROCESSING3", "IMAGE_2_PROCESSING4", "IMAGE_2_PROCESSING5", "IMAGE_2_PROCESSING6", "IMAGE_2_PROCESSING7"},
	{"IMAGE_3_GENERAL_TIMER", "IMAGE_3_CPU_RECYCLE", "IMAGE_3_CPU_TX_0", "IMAGE_3_CPU_TX_1", "", "", "", "", "IMAGE_3_PROCESSING0", "IMAGE_3_PROCESSING1", "IMAGE_3_PROCESSING2", "IMAGE_3_PROCESSING3", "IMAGE_3_PROCESSING4", "IMAGE_3_PROCESSING5", "IMAGE_3_PROCESSING6", "IMAGE_3_PROCESSING7"},
	{"IMAGE_4_GENERAL_TIMER", "IMAGE_4_SERVICE_QUEUES", "", "", "", "", "", "", "IMAGE_4_PROCESSING0", "IMAGE_4_PROCESSING1", "IMAGE_4_PROCESSING2", "IMAGE_4_PROCESSING3", "IMAGE_4_PROCESSING4", "IMAGE_4_PROCESSING5", "IMAGE_4_PROCESSING6", "IMAGE_4_PROCESSING7"},
	{"", "", "", "", "", "", "", "", "IMAGE_5_PROCESSING0", "IMAGE_5_PROCESSING1", "IMAGE_5_PROCESSING2", "IMAGE_5_PROCESSING3", "IMAGE_5_PROCESSING4", "IMAGE_5_PROCESSING5", "IMAGE_5_PROCESSING6", "IMAGE_5_PROCESSING7"},
	{"IMAGE_6_SPU_REQUEST", "", "IMAGE_6_CPU_FPM_BUFMNG_RELEASE", "IMAGE_6_FWSPC_IN", "IMAGE_6_FWSPC_OUT", "", "", "", "IMAGE_6_PROCESSING0", "IMAGE_6_PROCESSING1", "IMAGE_6_PROCESSING2", "IMAGE_6_PROCESSING3", "IMAGE_6_PROCESSING4", "IMAGE_6_PROCESSING5", "IMAGE_6_PROCESSING6", "IMAGE_6_PROCESSING7"},
	{"IMAGE_7_DHD_TX_COMPLETE_0", "IMAGE_7_DHD_TX_COMPLETE_1", "IMAGE_7_DHD_TX_COMPLETE_2", "IMAGE_7_DHD_RX_COMPLETE_0", "IMAGE_7_DHD_RX_COMPLETE_1", "IMAGE_7_DHD_RX_COMPLETE_2", "", "", "IMAGE_7_PROCESSING0", "IMAGE_7_PROCESSING1", "IMAGE_7_PROCESSING2", "IMAGE_7_PROCESSING3", "IMAGE_7_PROCESSING4", "IMAGE_7_PROCESSING5", "IMAGE_7_PROCESSING6", "IMAGE_7_PROCESSING7"},
	{"IMAGE_8_DHD_TIMER", "IMAGE_8_DHD_TX_POST_UPDATE_FIFO", "IMAGE_8_DHD_TX_POST_0", "IMAGE_8_DHD_TX_POST_1", "IMAGE_8_DHD_TX_POST_2", "", "", "", "IMAGE_8_PROCESSING0", "IMAGE_8_PROCESSING1", "IMAGE_8_PROCESSING2", "IMAGE_8_PROCESSING3", "IMAGE_8_PROCESSING4", "IMAGE_8_PROCESSING5", "IMAGE_8_PROCESSING6", "IMAGE_8_PROCESSING7"},
	{"IMAGE_9_GENERAL_TIMER", "IMAGE_9_CPU_RECYCLE", "IMAGE_9_CPU_TX_MCORE", "", "", "", "IMAGE_9_SPU_RESPONSE", "IMAGE_9_DATA_TRACE", "IMAGE_9_PROCESSING0", "IMAGE_9_PROCESSING1", "IMAGE_9_PROCESSING2", "IMAGE_9_PROCESSING3", "IMAGE_9_PROCESSING4", "IMAGE_9_PROCESSING5", "IMAGE_9_PROCESSING6", "IMAGE_9_PROCESSING7"},
	{"", "", "", "", "", "IMAGE_10_REPROCESSING_MCAST", "IMAGE_10_MULTICAST0", "IMAGE_10_MULTICAST1", "IMAGE_10_PROCESSING0", "IMAGE_10_PROCESSING1", "IMAGE_10_PROCESSING2", "IMAGE_10_PROCESSING3", "IMAGE_10_PROCESSING4", "IMAGE_10_PROCESSING5", "IMAGE_10_PROCESSING6", "IMAGE_10_PROCESSING7"},
	{"DS_TM_GENERAL_TIMER", "", "", "DS_TM_UPDATE_FIFO", "DS_TM_TX_TASK_DS_0", "", "", "", "DS_TM_PROCESSING0", "DS_TM_PROCESSING1", "DS_TM_PROCESSING2", "DS_TM_PROCESSING3", "", "", "", ""},
	{"DS_TM_1_GENERAL_TIMER", "", "", "DS_TM_1_UPDATE_FIFO", "DS_TM_1_TX_TASK_DS_0", "", "", "", "DS_TM_1_PROCESSING0", "DS_TM_1_PROCESSING1", "DS_TM_1_PROCESSING2", "DS_TM_1_PROCESSING3", "", "", "", ""},
	{"DS_TM_2_GENERAL_TIMER", "", "", "DS_TM_2_UPDATE_FIFO", "DS_TM_2_TX_TASK_DS_0", "", "", "", "DS_TM_2_COMMON_REPROCESSING", "DS_TM_2_SPDSVC_GEN", "DS_TM_2_SPDSVC_ANALYZER", "DS_TM_2_TCPSPDTEST_DOWNLOAD", "DS_TM_2_TCPSPDTEST_UPLOAD", "DS_TM_2_TCPSPDTEST_UPLOAD_TIMER", "", ""}
	};


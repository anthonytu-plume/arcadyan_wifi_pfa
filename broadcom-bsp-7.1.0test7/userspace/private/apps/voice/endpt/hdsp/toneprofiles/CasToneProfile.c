/***************************************************************************
*    <:copyright-BRCM:2000:proprietary:voice
*    
*       Copyright (c) 2000 Broadcom 
*       All Rights Reserved
*    
*     This program is the proprietary software of Broadcom and/or its
*     licensors, and may only be used, duplicated, modified or distributed pursuant
*     to the terms and conditions of a separate, written license agreement executed
*     between you and Broadcom (an "Authorized License").  Except as set forth in
*     an Authorized License, Broadcom grants no license (express or implied), right
*     to use, or waiver of any kind with respect to the Software, and Broadcom
*     expressly reserves all rights in and to the Software and all intellectual
*     property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
*     NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
*     BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
*    
*     Except as expressly set forth in the Authorized License,
*    
*     1. This program, including its structure, sequence and organization,
*        constitutes the valuable trade secrets of Broadcom, and you shall use
*        all reasonable efforts to protect the confidentiality thereof, and to
*        use this information only in connection with your use of Broadcom
*        integrated circuit products.
*    
*     2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
*        AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
*        WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
*        RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
*        ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
*        FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
*        COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
*        TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
*        PERFORMANCE OF THE SOFTWARE.
*    
*     3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
*        ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
*        INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
*        WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
*        IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
*        OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
*        SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
*        SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
*        LIMITED REMEDY.
*    :>
****************************************************************************
*
*    Filename: hdspToneProfileNorthAmerica.c
*
****************************************************************************
*    Description:
*
*     This file provide country specific tone profiles
*
****************************************************************************/

/* ---- Include Files ---------------------------------------------------- */

#include <hapi_pte.h>
#include "hdspToneProfile.h"


/* ---- Public Variables ------------------------------------------------- */


/* CAS Tone names, power level, profile */

const HDSP_CUSTOM_TONE gCASTones[] =
{

/*************************************************
** DTAS onhook local - Profile 0              **
*************************************************/
   { "DTAS ONHOOK",
      {
         /* Whole Repeat Count */
         0,
         /* number of frequency groups */
         1,
         /* Freq Groups */
         {
            /* Group 1 */
            {
               /* Power level (in -dB) */
               16,
               /* 4 FREQUENCIES */
               {2130, 2750, 0, 0},              /* 2130, 2750, 0, 0 Hz */
               /* 4 AMPLITUDES */
               {22656, 22656, 0, 0},            /* Amplitude = 0 dBm */
               /* frequency group repeat */
               0,
               /* number of frequencies and states */
               HAPI_PTE_MKFREQGRP_INFO( 2, 1 ),
               {
                  /* State 0 */
                  {
                     ( HAPI_PTE_CADTYPE_PULSEON | HAPI_PTE_CADBIT_EVENT | HAPI_PTE_CADBIT_COMPLETE ),      /* Pulse Type */
                     0,   /* Pulse Next State */
                     ( HAPI_PTE_CADBIT_FREQ1 | HAPI_PTE_CADBIT_FREQ2 ),         /* Pulse Frequency Mask */
                     100,                     /* Pulse Time */
                  },
                  /* State 1 - Not Used */
                  {0,0,0,0}
               }
            },
            /* Group 2 - not used */
            {
               /* Power level (in -dBM) */
               0,
               {0, 0, 0, 0},              /* 4 FREQUENCIES */
               {0, 0, 0, 0},              /* 4 AMPLITUDES */
               0,                    /* frequency group repeat */
               0,                    /* number of frequencies and states */
               {
                  /* State 0 - Not Used */
                  {0,0,0,0},
                  /* State 1 - Not Used */
                  {0,0,0,0}
               }
            },
            /* Group 3 - not used */
            {
               /* Power level (in -dBM) */
               0,
               {0, 0, 0, 0},              /* 4 FREQUENCIES */
               {0, 0, 0, 0},              /* 4 AMPLITUDES */
               0,                    /* frequency group repeat */
               0,                    /* number of frequencies and states */
               {
                  /* State 0 - Not Used */
                  {0,0,0,0},
                  /* State 1 - Not Used */
                  {0,0,0,0}
               }
            },
            /* Group 4 - not used */
            {
               /* Power level (in -dBM) */
               0,
               {0, 0, 0, 0},              /* 4 FREQUENCIES */
               {0, 0, 0, 0},              /* 4 AMPLITUDES */
               0,                    /* frequency group repeat */
               0,                    /* number of frequencies and states */
               {
                  /* State 0 - Not Used */
                  {0,0,0,0},
                  /* State 1 - Not Used */
                  {0,0,0,0}
               }
            },
            /* Group 5 - not used */
            {
               /* Power level (in -dBM) */
               0,
               {0, 0, 0, 0},              /* 4 FREQUENCIES */
               {0, 0, 0, 0},              /* 4 AMPLITUDES */
               0,                    /* frequency group repeat */
               0,                    /* number of frequencies and states */
               {
                  /* State 0 - Not Used */
                  {0,0,0,0},
                  /* State 1 - Not Used */
                  {0,0,0,0}
               }
            }
         }
      }
   },


/*************************************************
** DTAS offhook local - Profile 41              **
*************************************************/
   { "DTAS OFFHOOK",
      {
         /* Whole Repeat Count */
         0,
         /* number of frequency groups */
         2,
         /* Freq Groups */
         {
            /* Group 1 */
            {
               /* Power level (in -dB) */
               16,
               /* 4 FREQUENCIES */
               {2130, 2750, 0, 0},              /* 2130, 2750, 0, 0 Hz */
               /* 4 AMPLITUDES */
               {22656, 22656, 0, 0},            /* Amplitude = 0 dBm */
               /* frequency group repeat */
               0,
               /* number of frequencies and states */
               HAPI_PTE_MKFREQGRP_INFO( 2, 2 ),
               {
                  /* State 0 */
                  {
                     HAPI_PTE_CADTYPE_PULSEON,      /* Pulse Type */
                     HAPI_PTE_CADBITS_NEXTSTATE1,   /* Pulse Next State */
                     ( HAPI_PTE_CADBIT_FREQ1 | HAPI_PTE_CADBIT_FREQ2 ),         /* Pulse Frequency Mask */
                     80,                     /* Pulse Time */
                  },
                  /* State 1 */
                  {
                     ( HAPI_PTE_CADTYPE_PULSEOFF | HAPI_PTE_CADBIT_EVENT ),      /* Pulse Type */
                     HAPI_PTE_CADBITS_NEXTSTATE2,   /* Pulse Next State */
                     0,         /* Pulse Frequency Mask */
                     HDSP_DTMF_ACK_DELAY,                     /* Pulse Time */
                  },
               }
            },
            /* Group 2 */
            {
               /* Power level (in -dBM) */
               16,
               {0, 0, 0, 0},              /* 4 FREQUENCIES */
               {0, 0, 0, 0},              /* 4 AMPLITUDES */
               /* frequency group repeat */
               0,
               /* number of frequencies and states */
               HAPI_PTE_MKFREQGRP_INFO( 0, 1 ),
               {
                  /* State 0 */
                  {
                     ( HAPI_PTE_CADTYPE_PULSEOFF | HAPI_PTE_CADBIT_EVENT ),      /* Pulse Type */
                     0,   /* Pulse Next State */
                     0,         /* Pulse Frequency Mask */
                     HDSP_DELAY_PLACEHOLDER,                     /* Pulse Time */
                  },
                  /* State 1 - Not Used */
                  {0,0,0,0}
               }
            },
            /* Group 3 - not used */
            {
               /* Power level (in -dBM) */
               0,
               {0, 0, 0, 0},              /* 4 FREQUENCIES */
               {0, 0, 0, 0},              /* 4 AMPLITUDES */
               0,                    /* frequency group repeat */
               0,                    /* number of frequencies and states */
               {
                  /* State 0 - Not Used */
                  {0,0,0,0},
                  /* State 1 - Not Used */
                  {0,0,0,0}
               }
            },
            /* Group 4 - not used */
            {
               /* Power level (in -dBM) */
               0,
               {0, 0, 0, 0},              /* 4 FREQUENCIES */
               {0, 0, 0, 0},              /* 4 AMPLITUDES */
               0,                    /* frequency group repeat */
               0,                    /* number of frequencies and states */
               {
                  /* State 0 - Not Used */
                  {0,0,0,0},
                  /* State 1 - Not Used */
                  {0,0,0,0}
               }
            },
            /* Group 5 - not used */
            {
               /* Power level (in -dBM) */
               0,
               {0, 0, 0, 0},              /* 4 FREQUENCIES */
               {0, 0, 0, 0},              /* 4 AMPLITUDES */
               0,                    /* frequency group repeat */
               0,                    /* number of frequencies and states */
               {
                  /* State 0 - Not Used */
                  {0,0,0,0},
                  /* State 1 - Not Used */
                  {0,0,0,0}
               }
            }
         }
      }
   },
/*************************************************
** DTAS onhook local - Profile 0              **
*************************************************/
   { "JPN CAT",
      {
         /* Whole Repeat Count */
         0,
         /* number of frequency groups */
         2,
         /* Freq Groups */
         {
            /* Group 1 */
            {
               /* Power level (in -dB) */
               10,
               /* 4 FREQUENCIES */
               {852, 1633, 0, 0},              /* 852, 1633, 0, 0 Hz */
               /* 4 AMPLITUDES */
               {22656, 22656, 0, 0},            /* Amplitude = 0 dBm */
               /* frequency group repeat */
               0,
               /* number of frequencies and states */
               HAPI_PTE_MKFREQGRP_INFO( 2, 2 ),
               {
                  /* State 0 */
                  {
                     ( HAPI_PTE_CADTYPE_PULSEON ),      /* Pulse Type */
                     HAPI_PTE_CADBITS_NEXTSTATE1,   /* Pulse Next State */
                     ( HAPI_PTE_CADBIT_FREQ1 | HAPI_PTE_CADBIT_FREQ2 ),         /* Pulse Frequency Mask */
                     100,                     /* Pulse Time */
                  },
                  /* State 1 */
                  {
                     ( HAPI_PTE_CADTYPE_PULSEOFF ),      /* Pulse Type */
                     HAPI_PTE_CADBITS_NEXTSTATE0,   /* Pulse Next State */
                     0,         /* Pulse Frequency Mask */
                     100,                     /* Pulse Time */
                  }
               }
            },
            /* Group 2  */
            {
               /* Power level (in -dB) */
               10,
               /* 4 FREQUENCIES */
               {941, 1633, 0, 0},              /* 941, 1633, 0, 0 Hz */
               /* 4 AMPLITUDES */
               {22656, 22656, 0, 0},            /* Amplitude = 0 dBm */
               /* frequency group repeat */
               0,
               /* number of frequencies and states */
               HAPI_PTE_MKFREQGRP_INFO( 2, 2 ),
               {
                  /* State 0 */
                  {
                     HAPI_PTE_CADTYPE_PULSEON,      /* Pulse Type */
                     HAPI_PTE_CADBITS_NEXTSTATE1,   /* Pulse Next State */
                     ( HAPI_PTE_CADBIT_FREQ1 | HAPI_PTE_CADBIT_FREQ2 ),         /* Pulse Frequency Mask */
                     100,                     /* Pulse Time */
                  },
                  /* State 1 */
                  {
                     ( HAPI_PTE_CADTYPE_PULSEOFF | HAPI_PTE_CADBIT_EVENT | HAPI_PTE_CADBIT_COMPLETE ),      /* Pulse Type */
                     HAPI_PTE_CADBITS_NEXTSTATE0,   /* Pulse Next State */
                     0,         /* Pulse Frequency Mask */
                     600,                     /* Pulse Time */
                  },
               }
            },
            /* Group 3 */
            {
               /* Power level (in -dBM) */
               0,
               {0, 0, 0, 0},              /* 4 FREQUENCIES */
               {0, 0, 0, 0},              /* 4 AMPLITUDES */
               0,                    /* frequency group repeat */
               0,                    /* number of frequencies and states */
                  {
                  /* State 0 - Not Used */
                  {0,0,0,0},
                  /* State 1 - Not Used */
                  {0,0,0,0}
               }
            },
            /* Group 4 - not used */
            {
               /* Power level (in -dBM) */
               0,
               {0, 0, 0, 0},              /* 4 FREQUENCIES */
               {0, 0, 0, 0},              /* 4 AMPLITUDES */
               0,                    /* frequency group repeat */
               0,                    /* number of frequencies and states */
               {
                  /* State 0 - Not Used */
                  {0,0,0,0},
                  /* State 1 - Not Used */
                  {0,0,0,0}
               }
            },
            /* Group 5 - not used */
            {
               /* Power level (in -dBM) */
               0,
               {0, 0, 0, 0},              /* 4 FREQUENCIES */
               {0, 0, 0, 0},              /* 4 AMPLITUDES */
               0,                    /* frequency group repeat */
               0,                    /* number of frequencies and states */
               {
                  /* State 0 - Not Used */
                  {0,0,0,0},
                  /* State 1 - Not Used */
                  {0,0,0,0}
               }
            }
         }
      }
   }
};


/* ---- Private Constants and Types -------------------------------------- */
/* ---- Private Variables ------------------------------------------------ */
/* ---- Private Function Prototypes -------------------------------------- */
/* ---- Functions -------------------------------------------------------- */

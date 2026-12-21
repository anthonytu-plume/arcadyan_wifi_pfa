/******************************************************************************
 *
 * <:copyright-BRCM:2026:proprietary:standard
 *
 *    Copyright (c) 2026 Broadcom
 *    All Rights Reserved
 *
 *  This program is the proprietary software of Broadcom and/or its
 *  licensors, and may only be used, duplicated, modified or distributed pursuant
 *  to the terms and conditions of a separate, written license agreement executed
 *  between you and Broadcom (an "Authorized License").  Except as set forth in
 *  an Authorized License, Broadcom grants no license (express or implied), right
 *  to use, or waiver of any kind with respect to the Software, and Broadcom
 *  expressly reserves all rights in and to the Software and all intellectual
 *  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 *  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 *  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 *
 *  Except as expressly set forth in the Authorized License,
 *
 *  1. This program, including its structure, sequence and organization,
 *     constitutes the valuable trade secrets of Broadcom, and you shall use
 *     all reasonable efforts to protect the confidentiality thereof, and to
 *     use this information only in connection with your use of Broadcom
 *     integrated circuit products.
 *
 *  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *     PERFORMANCE OF THE SOFTWARE.
 *
 *  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *     LIMITED REMEDY.
 * :>
 *
 *****************************************************************************/

/*
 * ethoamctl_usage.c -- usage text.  The command surface here is the whole
 * external contract (specification section 4.2).
 */
#include <stdio.h>

#include "ethoamctl_usage.h"

void ethoamctl_usage(void)
{
    fputs(
"ethoamctl -- Ethernet OAM control (IEEE 802.3ah, IEEE 802.1ag, ITU-T Y.1731)\n"
"\n"
"Usage: ethoamctl <command> [options...]\n"
"       ethoamctl <instance> <action> [options...]\n"
"\n"
"Instances:\n"
"  3ah                       IEEE 802.3ah (EFM OAM)\n"
"  1ag | 1ag-2               IEEE 802.1ag (CFM)\n"
"  1731 | 1731-2             ITU-T Y.1731 (OAM & PM)\n"
"\n"
"802.3ah (EFM OAM):\n"
"  3ah start -i <ifname> -m <oamID> -f [+vr][+le][+lb][+ac] -e [--follow]\n"
"  3ah stop\n"
"  3ah cmd resetdsc\n"
"  3ah cmd loopback|linkfault|dyinggasp|critical <0|1> [strict]\n"
"  3ah cmd orgspecpdu <filepath>\n"
"\n"
"802.1ag / Y.1731 Service Instances:\n"
"  1ag|1ag-2   start -i <if> -d <md> [-l <lvl>] -a <ma> -m <mep> [-r <rmep>]\n"
"                    [-v <vlan>] [-w <vlan2>] [-s ccm [-t <interval>]] [--follow]\n"
"  1731|1731-2 start -i <if> -a <meg> [-l <lvl>] -m <mep> [-r <rmep>]\n"
"                    [-v <vlan>] [-w <vlan2>] [-s ccm [-t <interval>]] [--follow]\n"
"  <inst>      stop\n"
"\n"
"Dynamic MEP & Maintenance (<inst> = 1ag, 1ag-2, 1731, 1731-2):\n"
"  <inst> add     [-r <rmep>] [-m <mep> -i <if> [-v <vlan>] [-w <vlan2>]\n"
"                 [-s ccm [-t <interval>]]]\n"
"  <inst> delete  [-r <rmep>] [-m <mep>]\n"
"  <inst> enable|disable -m <mep> -s ccm [-t <interval>]\n"
"  <inst> send_lbm -m <mep> [-c <count>] <target_mac>\n"
"  <inst> send_ltm -m <mep> [-t <ttl>] <target_mac>\n"
"\n"
"Y.1731 Performance Measurement (<inst> = 1731, 1731-2):\n"
"  <inst> send_dmm|send_lmm|send_slm\n"
"                 -m <mep> -i <interval_ms> -t <timeout_ms> -c <count>\n"
"                 [-p <0-7>] <target_mac>\n"
"  send_lmm defaults to 2 probes; -c 1 is invalid (baseline + sample needed).\n"
"\n"
"TLV Configuration:\n"
"  <inst> tlv ccm|lbm|ltm senderid    <on|off> [<chassIdLen> <chassIdSubtype>\n"
"                                     <chassId> <mgmtDomLen> <mgmtDom>\n"
"                                     <mgmtAdrLen> <mgmtAdr>]\n"
"  <inst> tlv ccm         portstatus  <on|off> [<statusVal>]\n"
"  <inst> tlv ccm         ifstatus    <on|off> [<statusVal>]\n"
"  <inst> tlv lbm         data        <on|off> [<totalLen> <data>]\n"
"  <inst> tlv ccm|lbm|ltm orgspecific <on|off> [<totalLen> <oui> <subType> <val>]\n"
"  1731*  tlv lbm         testpattern <on|off> [<totalLen> <patType> <patData>]\n"
"\n"
"Global Diagnostics:\n"
"  status [<instance>]        One-shot operational state dump\n"
"  monitor [<instance>]       Continuous live event stream (read-only)\n"
"  --output-version           Print structured output format version\n"
"  --version, -v              Print software version and build timestamp\n"
"\n"
"Parameters Reference:\n"
"  CCM interval (-t): 1=3.3ms, 2=10ms, 3=100ms, 4=1s, 5=10s, 6=1m, 7=10m\n"
"  Ranges:            MEP [1-8191], Level [0-7], VLAN [1-4094], Priority [0-7]\n"
"  Exit codes:        0=OK, 1=Usage, 2=Daemon unreachable, 3=No MEP/Inst, 4=Timeout\n",
        stderr);
}

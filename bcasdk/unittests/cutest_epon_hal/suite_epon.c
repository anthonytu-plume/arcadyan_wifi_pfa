/***********************************************************************
*
*<:copyright-BRCM:2025:proprietary:standard
*
*   Copyright (c) 2025 Broadcom
*   All Rights Reserved
*
* This program is the proprietary software of Broadcom and/or its
* licensors, and may only be used, duplicated, modified or distributed pursuant
* to the terms and conditions of a separate, written license agreement executed
* between you and Broadcom (an "Authorized License").  Except as set forth in
* an Authorized License, Broadcom grants no license (express or implied), right
* to use, or waiver of any kind with respect to the Software, and Broadcom
* expressly reserves all rights in and to the Software and all intellectual
* property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
* NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
* BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
*
* Except as expressly set forth in the Authorized License,
*
* 1. This program, including its structure, sequence and organization,
*    constitutes the valuable trade secrets of Broadcom, and you shall use
*    all reasonable efforts to protect the confidentiality thereof, and to
*    use this information only in connection with your use of Broadcom
*    integrated circuit products.
*
* 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
*    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
*    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
*    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
*    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
*    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
*    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
*    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
*    PERFORMANCE OF THE SOFTWARE.
*
* 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
*    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
*    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
*    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
*    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
*    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
*    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
*    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
*    LIMITED REMEDY.
*:>
* *
************************************************************************/

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <inttypes.h>
#include "bcm_ulog.h"
#include "bcm_retcodes.h"
#include "CuTest.h"
#include "epon_hal.h"


/**
 * callback eponOnuStatusCallback.
 */
static void eponOnuStatusCallback(epon_onu_status_t status)
{
    const char *status_str;

    switch (status)
    {
        case EPON_ONU_STATUS_LOS:
            status_str = "LOS";
            break;
        case EPON_ONU_STATUS_DOWNSTREAM_SIGNAL_DETECTED:
            status_str = "DownstreamSignalDetected";
            break;
        case EPON_ONU_STATUS_REGISTRATION:
            status_str = "Registration";
            break;
        case EPON_ONU_STATUS_DEREGISTRATION:
            status_str = "Deregistration";
            break;
        default:
            status_str = "Unknown";
            break;
    }

    printf("\r\n ...ONU Status = %s (%d)\r\n", status_str, status);

}

/**
 * callback interfaceStatusCallback.
 */
static void interfaceStatusCallback(epon_onu_interface_info_t info)
{
    const char *status_str;

    switch (info.status)
    {
        case EPON_ONU_INTF_STATUS_LINK_DOWN:
            status_str = "Down";
            break;
        case EPON_ONU_INTF_STATUS_LINK_UP:
            status_str = "Up";
            break;
        default:
            status_str = "Unknown";
            break;
    }

    printf("\r\n ...Interface %s Status = %s\r\n", info.name, status_str);

}

/**
 * callback alarmCallback.
 */
static void alarmCallback(const epon_alarm_info_t *alarm_info)
{
    if (alarm_info->alarm_type == EPON_ALARM_TYPE_STANDARD)
    {
        printf("Standard alarm %d on LLID %u: %s\n",
            alarm_info->standard_alarm, alarm_info->llid,
            alarm_info->is_active ? "RAISED" : "CLEARED");
    }
    else
    {
        printf("Vendor alarm %d on LLID %u: %s\n",
            alarm_info->vendor_alarm, alarm_info->llid,
            alarm_info->is_active ? "RAISED" : "CLEARED");
    }
}


/** 
 * Verify epon_hal_init initializes the EPON HAL successfully.
 */
void eponHalInit(CuTest *tc __attribute__((unused)))
{
    char answer[10] = {0};
    epon_hal_config_t halConfig;
    int rc;

    sleep(1);

    printf("\r\n === Testing eponHalInit =======\r\n");
    fflush(stdout);
   
    while ((answer[0] != 'y') && (answer[0] != 'Y') && (answer[0] != 'n') && (answer[0] != 'N'))
    {
        printf("\r\n Please input [y/n] to do eponHalInit or not\n");
        fflush(stdout);
        scanf("%s", answer);
    }

    if ((answer[0] == 'y') || (answer[0] == 'Y'))
    {
        memset(&halConfig, 0, sizeof(halConfig));
        halConfig.struct_size = sizeof(epon_hal_config_t);
        halConfig.status_callback = eponOnuStatusCallback;
        halConfig.interface_status_callback = interfaceStatusCallback;
        halConfig.alarm_callback = alarmCallback;
        rc = epon_hal_init(&halConfig);
        
        if (rc != 0)
        {
            bcmuLog_error("epon_hal_init failed ret=%d", rc);
            exit(-1);
        }

        /* Sleep for a few seconds to ensure data model is completely initialized. */
        sleep(5);

        bcmuLog_debug("Passed.");
        CuAssertTrue(tc, (rc == 0));
    }

    printf("\r\n You can first finish the OAM config.");
    printf("\r\n Please input any key to continue...");
    getchar();  /* Clear any leftover newline from previous input */
    getchar();  /* Wait for actual user input */
}

/** 
 * Verify epon_hal_deinit deinitializes the EPON HAL successfully.
 */
void eponHalDeInit(CuTest *tc __attribute__((unused))){
    char answer[10] = {0};
    int rc = 0;

    sleep(1);

    printf("\r\n === Testing epon_hal_deinit =======\r\n");
    fflush(stdout);

    while ((answer[0] != 'y') && (answer[0] != 'Y') && (answer[0] != 'n') && (answer[0] != 'N'))
    {
        printf("\r\n Please input [y/n] to test epon_hal_deinit or not (WARNING: Will exit EPON stack!)\n");
        fflush(stdout);
        scanf("%s", answer);
    }

    if ((answer[0] == 'y') || (answer[0] == 'Y'))
    {
        rc = epon_hal_deinit();
        printf("EPON stack deinitialized.\r\n");
    }

    memset(answer, 0, sizeof(answer));
    while ((answer[0] != 'y') && (answer[0] != 'Y') && (answer[0] != 'n') && (answer[0] != 'N'))
    {
        printf("\r\n Please input [y/n] to test epon_hal_init after deinit\n");
        scanf("%s", answer);
    }
    if ((answer[0] == 'y') || (answer[0] == 'Y'))
    {
        epon_hal_config_t halConfig;
        halConfig.struct_size = sizeof(epon_hal_config_t);
        halConfig.status_callback = eponOnuStatusCallback;
        halConfig.interface_status_callback = interfaceStatusCallback;
        halConfig.alarm_callback = alarmCallback;
        rc = epon_hal_init(&halConfig);

        if (rc != 0)
            bcmuLog_error("epon_hal_init failed ret=%d", rc);
        else
           printf("epon_hal_init again pass.\r\n");

        /* Sleep for a few seconds to ensure data model is completely initialized. */
        sleep(5);

    }

    CuAssertTrue(tc, (rc == 0));
}

/**
 * Verify epon_hal_get_version returns valid version information.
 */
void getEponHalVersion(CuTest *tc)
{
    int rc;

    printf("\r\n === Testing epon_hal_get_version =======\r\n");
    bcmuLog_notice("starting...");

    rc = epon_hal_get_version();

    printf("...API Version: 0x%08x\r\n", rc);

    CuAssertTrue(tc, (rc != 0));
}

/**
 * Verify epon_hal_get_link_stats returns valid link statistics.
 */
void getEponLinkStats(CuTest *tc)
{
    epon_hal_link_stats_t stats;
    int rc;

    printf("\r\n === Testing epon_hal_get_link_stats =======\r\n");
    bcmuLog_notice("starting...");

    memset(&stats, 0, sizeof(stats));
    stats.struct_size = sizeof(epon_hal_link_stats_t);
    rc = epon_hal_get_link_stats(&stats);

    printf("\r\n === Link Statistics ===\r\n");
    printf("Bytes Sent:             %" PRIu64 "\r\n", stats.bytes_sent);
    printf("Bytes Received:         %" PRIu64 "\r\n", stats.bytes_received);
    printf("Packets Sent:           %" PRIu64 "\r\n", stats.packets_sent);
    printf("Packets Received:       %" PRIu64 "\r\n", stats.packets_received);
    printf("Errors Sent:            %" PRIu64 "\r\n", stats.errors_sent);
    printf("Errors Received:        %" PRIu64 "\r\n", stats.errors_received);
    printf("Discard Packets Sent:   %" PRIu64 "\r\n", stats.discard_packets_sent);
    printf("Discard Packets Recv:   %" PRIu64 "\r\n", stats.discard_packets_received);
    printf("Max Bit Rate:           %u\r\n", stats.max_bit_rate);
    printf("FEC Corrected:          %" PRIu64 "\r\n", stats.fec_corrected);
    printf("FEC Uncorrectable:      %" PRIu64 "\r\n", stats.fec_uncorrectable);
    printf("Broadcast Pkts Sent:    %" PRIu64 "\r\n", stats.broadcast_packets_sent);
    printf("Broadcast Pkts Recv:    %" PRIu64 "\r\n", stats.broadcast_packets_received);
    printf("Multicast Pkts Sent:    %" PRIu64 "\r\n", stats.multicast_packets_sent);
    printf("Multicast Pkts Recv:    %" PRIu64 "\r\n", stats.multicast_packets_received);
    printf("Ranging Resyncs:        %" PRIu64 "\r\n", stats.ranging_resyncs);
    printf("MAC Resets:             %" PRIu64 "\r\n", stats.mac_resets);

    CuAssertTrue(tc, (rc == 0));
}

/**
 * Verify epon_hal_get_transceiver_stats returns valid transceiver data.
 */
void getEponTransceiverStats(CuTest *tc)
{
    epon_hal_transceiver_stats_t stats;
    int rc;

    printf("\r\n === Testing epon_hal_get_transceiver_stats =======\r\n");
    bcmuLog_notice("starting...");

    memset(&stats, 0, sizeof(stats));
    stats.struct_size = sizeof(epon_hal_transceiver_stats_t);
    rc = epon_hal_get_transceiver_stats(&stats);

    printf("\r\n === Transceiver Statistics ===\r\n");
    printf("Transmit Optical Level:       %.2f dBm\r\n", stats.transmit_optical_level);
    printf("Optical Signal Level:         %.2f dBm\r\n", stats.optical_signal_level);
    printf("Lower Optical Threshold:      %.2f dBm\r\n", stats.lower_optical_threshold);
    printf("Upper Optical Threshold:      %.2f dBm\r\n", stats.upper_optical_threshold);
    printf("Lower Tx Power Threshold:     %.2f dBm\r\n", stats.lower_transmit_power_threshold);
    printf("Upper Tx Power Threshold:     %.2f dBm\r\n", stats.upper_transmit_power_threshold);
    printf("Bias Current:                 %.2f mA\r\n", stats.bias_current);
    printf("Temperature:                  %.2f C\r\n", stats.temperature);
    printf("Supply Voltage:               %.2f V\r\n", stats.supply_voltage);

    CuAssertTrue(tc, (rc == 0));
}

/**
 * Verify epon_hal_get_llid_info returns valid LLID information.
 */
void getEponLlidInfo(CuTest *tc)
{
    epon_llid_list_t llid_list;
    int rc;
    uint32_t i;
    const char *mode_str, *state_str, *fwd_str;

    printf("\r\n === Testing epon_hal_get_llid_info =======\r\n");
    bcmuLog_notice("starting...");

    memset(&llid_list, 0, sizeof(llid_list));
    rc = epon_hal_get_llid_info(&llid_list);

    if (rc == 0)
    {
        printf("\r\n === LLID List Information ===\r\n");
        printf("Max LLID Count:     %u\r\n", llid_list.max_llid_count);
        printf("Active LLID Count:  %u\r\n", llid_list.llid_count);

        if (llid_list.llid_count > 0 && llid_list.llid_list != NULL)
        {
            for (i = 0; i < llid_list.llid_count; i++)
            {
                epon_llid_info_t *llid_info = &llid_list.llid_list[i];

                // Convert mode enum to string
                switch (llid_info->mode)
                {
                    case EPON_LLID_MODE_UNICAST:
                        mode_str = "Unicast";
                        break;
                    case EPON_LLID_MODE_BROADCAST:
                        mode_str = "Broadcast/Multicast";
                        break;
                    default:
                        mode_str = "Unknown";
                        break;
                }

                // Convert state enum to string
                switch (llid_info->state)
                {
                    case EPON_LLID_STATE_UNREGISTERED:
                        state_str = "Unregistered";
                        break;
                    case EPON_LLID_STATE_REGISTERING:
                        state_str = "Registering";
                        break;
                    case EPON_LLID_STATE_REGISTERED:
                        state_str = "Registered";
                        break;
                    case EPON_LLID_STATE_DEREGISTERING:
                        state_str = "Deregistering";
                        break;
                    case EPON_LLID_STATE_FAILED:
                        state_str = "Failed";
                        break;
                    default:
                        state_str = "Unknown";
                        break;
                }

                // Convert forwarding state enum to string
                switch (llid_info->forwarding_state)
                {
                    case EPON_LLID_FORWARDING_DISABLED:
                        fwd_str = "Disabled";
                        break;
                    case EPON_LLID_FORWARDING_ENABLED:
                        fwd_str = "Enabled";
                        break;
                    case EPON_LLID_FORWARDING_LEARNING:
                        fwd_str = "Learning";
                        break;
                    default:
                        fwd_str = "Unknown";
                        break;
                }

                printf("\r\n --- LLID[%u] Information ---\r\n", i);
                printf("LLID Value:         0x%04x\r\n", llid_info->llid_value);
                printf("Mode:               %s\r\n", mode_str);
                printf("State:              %s\r\n", state_str);
                printf("Forwarding State:   %s\r\n", fwd_str);
                printf("Encryption Enabled: %s\r\n", llid_info->encryption_enabled ? "Yes" : "No");
                printf("Local MAC:          %02x:%02x:%02x:%02x:%02x:%02x\r\n",
                       llid_info->local_mac_address[0], llid_info->local_mac_address[1], llid_info->local_mac_address[2],
                       llid_info->local_mac_address[3], llid_info->local_mac_address[4], llid_info->local_mac_address[5]);
            }

            // Free the allocated memory
            if (llid_list.llid_list != NULL)
            {
                free(llid_list.llid_list);
                llid_list.llid_list = NULL;
            }
        }
        else
        {
            printf("No active LLIDs found.\r\n");
        }
    }
    else
    {
        printf("Failed to retrieve LLID information (rc=%d)\r\n", rc);
    }

    CuAssertTrue(tc, (rc == 0));
}

/**
 * Verify epon_hal_get_manufacturer_info returns valid manufacturer data.
 */
void getEponManufacturerInfo(CuTest *tc)
{
    epon_onu_manufacturer_info_t mfr_info;
    int rc;

    printf("\r\n === Testing epon_hal_get_manufacturer_info =======\r\n");
    bcmuLog_notice("starting...");

    memset(&mfr_info, 0, sizeof(mfr_info));
    mfr_info.struct_size = sizeof(epon_onu_manufacturer_info_t);
    rc = epon_hal_get_manufacturer_info(&mfr_info);

    printf("\r\n === Manufacturer Information ===\r\n");
    printf("Manufacturer:     %s\r\n", mfr_info.manufacturer);
    printf("Model Number:     %s\r\n", mfr_info.model_number);
    printf("Hardware Version: %s\r\n", mfr_info.hardware_version);
    printf("Software Version: %s\r\n", mfr_info.software_version);
    printf("Serial Number:    %s\r\n", mfr_info.serial_number);
    printf("Vendor OUI:       %02x:%02x:%02x\r\n",
           mfr_info.vendor_oui[0], mfr_info.vendor_oui[1], mfr_info.vendor_oui[2]);

    CuAssertTrue(tc, (rc == 0));
}

/**
 * Verify epon_hal_get_link_info returns valid link configuration.
 */
void getEponLinkInfo(CuTest *tc)
{
    epon_hal_link_info_t link_info;
    int rc;
    const char *enc_str;

    printf("\r\n === Testing epon_hal_get_link_info =======\r\n");
    bcmuLog_notice("starting...");

    memset(&link_info, 0, sizeof(link_info));
    rc = epon_hal_get_link_info(&link_info);

    // Convert encryption enum to string
    switch (link_info.encryption)
    {
        case EPON_ENCRYPTION_MODE_DISABLED:
            enc_str = "Disabled";
            break;
        case EPON_ENCRYPTION_MODE_AES_128:
            enc_str = "AES-128";
            break;
        case EPON_ENCRYPTION_MODE_TRIPLE_CHURNING:
            enc_str = "TripleChurning";
            break;
        case EPON_ENCRYPTION_MODE_AES_256:
            enc_str = "AES-256";
            break;
        default:
            enc_str = "Unknown";
            break;
    }

    printf("\r\n === Link Information ===\r\n");
    printf("Operational Mode: %s\r\n", link_info.mode);  // mode is already a string
    printf("Encryption Mode:  %s\r\n", enc_str);

    CuAssertTrue(tc, (rc == 0));
}

/**
 * Verify epon_hal_get_interface_list returns valid interface list.
 */
void getEponInterfaceList(CuTest *tc)
{
    epon_interface_list_t if_list;
    int rc;
    uint32_t i;

    printf("\r\n === Testing epon_hal_get_interface_list =======\r\n");
    bcmuLog_notice("starting...");

    memset(&if_list, 0, sizeof(if_list));
    rc = epon_hal_get_interface_list(&if_list);

    printf("\r\n === Interface List (count=%u) ===\r\n", if_list.interface_count);
    for (i = 0; i < if_list.interface_count; i++)
    {
        printf("Interface[%u]: %s - %s\r\n", i, if_list.interface[i].name,
               (if_list.interface[i].status == EPON_ONU_INTF_STATUS_LINK_UP) ? "LinkUp" : "LinkDown");
    }

    CuAssertTrue(tc, (rc == 0));
    CuAssertTrue(tc, (if_list.interface_count > 0));
}

/**
 * Verify epon_hal_get_olt_info returns valid OLT information.
 */
void getEponOltInfo(CuTest *tc)
{
    epon_olt_info_t olt_info;
    int rc;

    printf("\r\n === Testing epon_hal_get_olt_info =======\r\n");
    bcmuLog_notice("starting...");

    memset(&olt_info, 0, sizeof(olt_info));
    olt_info.struct_size = sizeof(epon_olt_info_t);
    rc = epon_hal_get_olt_info(&olt_info);

    printf("\r\n === OLT Information ===\r\n");
    printf("OLT MAC Address: %02x:%02x:%02x:%02x:%02x:%02x\r\n",
           olt_info.mac_address[0], olt_info.mac_address[1], olt_info.mac_address[2],
           olt_info.mac_address[3], olt_info.mac_address[4], olt_info.mac_address[5]);
    printf("Vendor OUI:      %02x:%02x:%02x\r\n",
           olt_info.vendor_oui[0], olt_info.vendor_oui[1], olt_info.vendor_oui[2]);

    CuAssertTrue(tc, (rc == 0));
}

/**
 * Verify dpoe_hal_get_cpe_mac_table returns valid CPE MAC table.
 */
void getDpoeCpeMacTable(CuTest *tc)
{
    dpoe_cpe_mac_table_t cpe_table;
    int rc;
    uint32_t i;

    printf("\r\n === Testing dpoe_hal_get_cpe_mac_table =======\r\n");
    bcmuLog_notice("starting...");
   
    memset(&cpe_table, 0, sizeof(cpe_table));
    rc = dpoe_hal_get_cpe_mac_table(&cpe_table);

    printf("\r\n === DPoE CPE MAC Table ===\r\n");
    printf("Max CPE:           %u\r\n", cpe_table.max_cpe);
    printf("Static CPE Count:  %u\r\n", cpe_table.static_cpe_count);
    printf("Dynamic CPE Count: %u\r\n", cpe_table.dynamic_cpe_count);
    printf("Total Entry Count: %u\r\n", cpe_table.static_cpe_count + cpe_table.dynamic_cpe_count);

    // Print CPE entries (limit to first 10 for readability)
    uint32_t total_count = cpe_table.static_cpe_count + cpe_table.dynamic_cpe_count;
    for (i = 0; i < total_count && i < 10; i++)
    {
        printf("CPE[%u]: %02x:%02x:%02x:%02x:%02x:%02x - %s (age=%u)\r\n", i,
               cpe_table.cpe_list[i].mac_address[0], cpe_table.cpe_list[i].mac_address[1],
               cpe_table.cpe_list[i].mac_address[2], cpe_table.cpe_list[i].mac_address[3],
               cpe_table.cpe_list[i].mac_address[4], cpe_table.cpe_list[i].mac_address[5],
               (cpe_table.cpe_list[i].type == DPOE_CPE_MAC_STATIC) ? "Static" : "Dynamic",
               cpe_table.cpe_list[i].age_time);
    }

    // Free the allocated memory
    if (cpe_table.cpe_list != NULL)
    {
        free(cpe_table.cpe_list);
    }

    CuAssertTrue(tc, (rc == 0));
}

/**
 * Verify epon_hal_clear_stats clears statistics successfully.
 */
void setEponClearStats(CuTest *tc)
{
    int rc;
    char answer[10] = {0};
    epon_hal_link_stats_t stats_before, stats_after;

    sleep(1);

    printf("\r\n === Testing epon_hal_clear_stats =======\r\n");
    fflush(stdout);

    while ((answer[0] != 'y') && (answer[0] != 'Y') && (answer[0] != 'n') && (answer[0] != 'N'))
    {
        printf("\r\n Please input [y/n] to test clear stats or not\n");
        fflush(stdout);
        scanf("%s", answer);
    }

    if ((answer[0] == 'y') || (answer[0] == 'Y'))
    {
        // Get stats before clear
        memset(&stats_before, 0, sizeof(stats_before));
        stats_before.struct_size = sizeof(epon_hal_link_stats_t);
        rc = epon_hal_get_link_stats(&stats_before);
        CuAssertTrue(tc, (rc == 0));

        printf("Stats before clear:\r\n");
        printf("  Packets Sent: %" PRIu64 "\r\n", stats_before.packets_sent);
        printf("  Packets Recv: %" PRIu64 "\r\n", stats_before.packets_received);

        // Clear stats
        rc = epon_hal_clear_stats();
        CuAssertTrue(tc, (rc == 0));

        // Get stats after clear
        sleep(1);
        memset(&stats_after, 0, sizeof(stats_after));
        stats_after.struct_size = sizeof(epon_hal_link_stats_t);
        rc = epon_hal_get_link_stats(&stats_after);
        CuAssertTrue(tc, (rc == 0));

        printf("Stats after clear:\r\n");
        printf("  Packets Sent: %" PRIu64 "\r\n", stats_after.packets_sent);
        printf("  Packets Recv: %" PRIu64 "\r\n", stats_after.packets_received);

        printf("Clear stats completed.\r\n");
    }
}

/**
 * Verify epon_hal_reset_onu resets ONU successfully.
 */
void setEponResetOnu(CuTest *tc)
{
    char answer[10] = {0};
    int rc;

    sleep(1); /* Wait for asynchronous kernel logs to finish printing */

    printf("\r\n === Testing epon_hal_reset_onu =======\r\n");
    fflush(stdout);

    while ((answer[0] != 'y') && (answer[0] != 'Y') && (answer[0] != 'n') && (answer[0] != 'N'))
    {
        printf("\r\n Please input [y/n] to test ResetOnu or not (WARNING: Will reset ONU!)\n");
        fflush(stdout);
        scanf("%s", answer);
    }

    if ((answer[0] == 'y') || (answer[0] == 'Y'))
    {
        rc = epon_hal_reset_onu();
        CuAssertTrue(tc, (rc == 0));
        printf("ONU reset initiated.\r\n");
        
        /* 
         * Add a delay to wait for asynchronous kernel logs to finish printing
         * before the next interactive prompt is displayed, preventing console output corruption.
         */
        sleep(2);
    }
    else
    {
        CuAssertTrue(tc, 1);
    }
}

/**
 * Verify epon_hal_factory_reset performs factory reset successfully.
 */
void setEponFactoryReset(CuTest *tc)
{
    char answer[10] = {0};
    int rc;

    sleep(1); /* Wait for asynchronous kernel logs to finish printing */
    
    printf("\r\n === Testing epon_hal_factory_reset =======\r\n");
    fflush(stdout);

    while ((answer[0] != 'y') && (answer[0] != 'Y') && (answer[0] != 'n') && (answer[0] != 'N'))
    {
        printf("\r\n Please input [y/n] to test FactoryReset or not (WARNING: Will factory reset!)\n");
        fflush(stdout);
        scanf("%s", answer);
    }

    if ((answer[0] == 'y') || (answer[0] == 'Y'))
    {
        rc = epon_hal_factory_reset();
        CuAssertTrue(tc, (rc == 0));
        printf("Factory reset initiated.\r\n");
        
        /* 
         * Add a delay to wait for asynchronous kernel logs to finish printing
         * before the next interactive prompt is displayed, preventing console output corruption.
         */
        sleep(2);
    }
    else
    {
        CuAssertTrue(tc, 1);
    }
}

/**
 * Verify epon_hal_set_oam_log_mask sets OAM log mask successfully.
 */
void setEponOamLogMask(CuTest *tc)
{
    uint32_t log_mask;
    int rc;
    char answer[10] = {0};

    sleep(1);

    printf("\r\n === Testing epon_hal_set_oam_log_mask =======\r\n");
    fflush(stdout);

    while ((answer[0] != 'y') && (answer[0] != 'Y') && (answer[0] != 'n') && (answer[0] != 'N'))
    {
        printf("\r\n Please input [y/n] to test set OAM log mask or not\n");
        fflush(stdout);
        scanf("%s", answer);
    }

    if ((answer[0] == 'y') || (answer[0] == 'Y'))
    {
        printf("Enter OAM log mask (hex, e.g., 0x1F for all): ");
        scanf("%x", &log_mask);

        rc = epon_hal_set_oam_log_mask(log_mask);
        CuAssertTrue(tc, (rc == 0));
        printf("OAM log mask set to 0x%08x\r\n", log_mask);

        if (log_mask != 0)
        {
            printf("\r\n[WARNING] OAM messages may flood the console.\r\n");
            printf("OAM logging will automatically stop after 5 seconds to prevent console lockup...\r\n");
            
            sleep(5);
            
            epon_hal_set_oam_log_mask(0);
            printf("OAM log mask automatically reset to 0x00000000.\r\n");
            sleep(1);
        }
    }
    else
    {
        CuAssertTrue(tc, 1);
    }
}

/**
 * Comprehensive test to display all EPON information.
 */
void getEponAllInfo(CuTest *tc)
{
    int rc = 0;
    int passed = 1;
    uint32_t version;
    epon_onu_manufacturer_info_t mfr_info;
    epon_hal_link_info_t link_info;
    epon_olt_info_t olt_info;

    bcmuLog_notice("\n %s starting...", __FUNCTION__);

    printf("\r\n === EPON Comprehensive Information ===\r\n");

    // Get HAL version
    version = epon_hal_get_version();
    printf("\n=== HAL Version ===\n");
    printf("Version: %u.%u.%u\n", (version >> 24) & 0xFF, (version >> 16) & 0xFF, version & 0xFFFF);
    printf("API Version: 0x%08x\n", version);

    // Note: ONU status is provided via callback (status_callback in epon_hal_config_t)
    // and cannot be queried directly

    // Get manufacturer info
    memset(&mfr_info, 0, sizeof(mfr_info));
    mfr_info.struct_size = sizeof(epon_onu_manufacturer_info_t);
    rc = epon_hal_get_manufacturer_info(&mfr_info);
    printf("\n=== Manufacturer Info ===\n");
    printf("Manufacturer:     %s\n", mfr_info.manufacturer);
    printf("Model Number:     %s\n", mfr_info.model_number);
    printf("Hardware Version: %s\n", mfr_info.hardware_version);
    printf("Software Version: %s\n", mfr_info.software_version);
    printf("Serial Number:    %s\n", mfr_info.serial_number);
    CuAssertTrue(tc, (rc == 0));

    // Get link info
    memset(&link_info, 0, sizeof(link_info));
    rc = epon_hal_get_link_info(&link_info);
    printf("\n=== Link Info ===\n");
    printf("Mode:       %s\n", link_info.mode);  // mode is a string
    printf("Encryption: %d\n", link_info.encryption);
    CuAssertTrue(tc, (rc == 0));

    // Get OLT info
    memset(&olt_info, 0, sizeof(olt_info));
    olt_info.struct_size = sizeof(epon_olt_info_t);
    rc = epon_hal_get_olt_info(&olt_info);
    printf("\n=== OLT Info ===\n");
    printf("MAC: %02x:%02x:%02x:%02x:%02x:%02x\n",
           olt_info.mac_address[0], olt_info.mac_address[1], olt_info.mac_address[2],
           olt_info.mac_address[3], olt_info.mac_address[4], olt_info.mac_address[5]);
    CuAssertTrue(tc, (rc == 0));

    CuAssertTrue(tc, passed);
    if (passed)
    {
        printf("\nAll comprehensive tests passed.\n");
    }
}

/*
 * Put this function at the bottom of the file.
 * It registers this suite of tests with the main tester.
 */
CuSuite *eponGetSuite()
{
    CuSuite *suite = CuSuiteNew("epon_hal");

    SUITE_ADD_TEST(suite, eponHalInit);
    SUITE_ADD_TEST(suite, getEponHalVersion);
    SUITE_ADD_TEST(suite, getEponAllInfo);
    SUITE_ADD_TEST(suite, getEponLinkStats);
    SUITE_ADD_TEST(suite, getEponTransceiverStats);
    SUITE_ADD_TEST(suite, getEponLlidInfo);
    SUITE_ADD_TEST(suite, getEponManufacturerInfo);
    SUITE_ADD_TEST(suite, getEponLinkInfo);
    SUITE_ADD_TEST(suite, getEponInterfaceList);
    SUITE_ADD_TEST(suite, getEponOltInfo);
    SUITE_ADD_TEST(suite, getDpoeCpeMacTable);
    SUITE_ADD_TEST(suite, setEponClearStats);
    SUITE_ADD_TEST(suite, setEponOamLogMask);
    SUITE_ADD_TEST(suite, setEponResetOnu);
    SUITE_ADD_TEST(suite, setEponFactoryReset);
    SUITE_ADD_TEST(suite, eponHalDeInit);

    return suite;
}


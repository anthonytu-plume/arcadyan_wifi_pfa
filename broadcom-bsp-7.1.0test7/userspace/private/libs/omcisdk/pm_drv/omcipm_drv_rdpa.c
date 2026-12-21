/***********************************************************************
 *
 *  Copyright (c) 2023 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2023:proprietary:omcid

 This program is the proprietary software of Broadcom and/or its
 licensors, and may only be used, duplicated, modified or distributed pursuant
 to the terms and conditions of a separate, written license agreement executed
 between you and Broadcom (an "Authorized License").  Except as set forth in
 an Authorized License, Broadcom grants no license (express or implied), right
 to use, or waiver of any kind with respect to the Software, and Broadcom
 expressly reserves all rights in and to the Software and all intellectual
 property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.

 Except as expressly set forth in the Authorized License,

 1. This program, including its structure, sequence and organization,
    constitutes the valuable trade secrets of Broadcom, and you shall use
    all reasonable efforts to protect the confidentiality thereof, and to
    use this information only in connection with your use of Broadcom
    integrated circuit products.

 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
    PERFORMANCE OF THE SOFTWARE.

 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
    LIMITED REMEDY.
:>
 *
 ************************************************************************/

/*****************************************************************************
*    Description:
*
*      The integration between the OMCI PM counter API library (OMCI PM DRV)
*      and Runner RDPA. It is used for the statistics collection on the
*      ingress-side (UNI upstream, GEM downstream).
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#define PARSER_BC_MC_SUPPORT
#include "user_api.h"
#include "omcipm_drv_api.h"
#include "omcipm_drv_util.h"
#include "omcicust_defs.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

#define rdpa_rc_2_pm_sts(_rc) \
  (((_rc) == 0) ? OMCI_PM_STATUS_SUCCESS : OMCI_PM_STATUS_ERROR)


/* ---- Private Function Prototypes --------------------------------------- */

static UINT8 get_ic_prio(BCM_OMCI_PM_COUNTER_FILTERS *filter);
static uint32_t get_ic_fieldmask(BCM_OMCI_PM_COUNTER_FILTERS *filter,
  bdmf_boolean is_gem);
static bdmf_boolean is_ic_filter_created(rdpa_ic_type type,
  uint32_t prty, bdmf_object_handle *obj);
static int add_ic_generic_filter(uint32_t field_mask,
  int prty, bdmf_object_handle *obj);
static int add_ic_flow(BCM_OMCI_EXTPM_CTRL *ctlP, bdmf_object_handle *obj,
  UINT64 *flow_idx);


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  get_ic_prio
*  PURPOSE:   Get Ingress Classifier rule priority.
*  PARAMETERS:
*      filter - Ethernet Frame Extended PM counter filters.
*  RETURNS:
*      Priority.
*  NOTES:
*      The actual priority value does not matter. Note IC stops the lookup
*      when a match hits.
*****************************************************************************/
static UINT8 get_ic_prio(BCM_OMCI_PM_COUNTER_FILTERS *filter)
{
    UINT8 prio = 0;

    if ((filter->vid != (UINT16)OMCI_DONT_CARE) &&
      (filter->pbit != (UINT8)OMCI_DONT_CARE))
    {
        prio = 3;
    }
    else if (filter->vid != (UINT16)OMCI_DONT_CARE)
    {
        prio = 2;
    }
    else if (filter->pbit != (UINT8)OMCI_DONT_CARE)
    {
        prio = 1;
    }

    return prio;
}

/*****************************************************************************
*  FUNCTION:  get_ic_fieldmask
*  PURPOSE:   Get Ingress Classifier field mask.
*  PARAMETERS:
*      filter - Ethernet Frame Extended PM counter filters.
*      is_gem - 1 for GEM port, 0 otherwise.
*  RETURNS:
*      Field mask.
*  NOTES:
*      None.
*****************************************************************************/
static uint32_t get_ic_fieldmask(BCM_OMCI_PM_COUNTER_FILTERS *filter,
  bdmf_boolean is_gem)
{
    /* Always include INGRESS_PORT and MC. */
    uint32_t field_mask = RDPA_IC_MASK_INGRESS_PORT | RDPA_IC_MASK_MC;

    if (is_gem)
    {
        field_mask |= RDPA_IC_MASK_GEM_FLOW;
    }

    if (filter->vid != (UINT16)OMCI_DONT_CARE)
    {
        field_mask |= RDPA_IC_MASK_OUTER_VID;
    }

    if (filter->pbit != (UINT8)OMCI_DONT_CARE)
    {
        field_mask |= RDPA_IC_MASK_OUTER_PBIT;
    }

    return field_mask;
}

/*****************************************************************************
*  FUNCTION:  is_ic_filter_created
*  PURPOSE:   Find created Ingress Classifier generic filter, using type,
*             and prty.
*  PARAMETERS:
*      type - Ingress Classifier rule type.
*      prty - Ingress Classifier priority.
*      obj - RDPA object handle (output).
*  RETURNS:
*      0 if success, non-zero otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static bdmf_boolean is_ic_filter_created(rdpa_ic_type type,
  uint32_t prty, bdmf_object_handle *obj)
{
    bdmf_object_handle ic_obj = 0;
    rdpa_ic_cfg_t cfg = {0};
    bdmf_boolean found = 0;

    *obj = 0;
    while ((ic_obj = bdmf_get_next(rdpa_ingress_class_drv(), ic_obj, NULL)))
    {
        rdpa_ingress_class_cfg_get(ic_obj, &cfg);
        if ((cfg.type != type) || (cfg.prty != prty))
        {
            continue;
        }

        found = 1;
        *obj = ic_obj;
        break;
    }

    OMCIPM_LOG_DEBUG("prty=%d, found=%d\n", prty, found);

    return found;
}

/*****************************************************************************
*  FUNCTION:  add_ic_generic_filter
*  PURPOSE:   Add RDPA Ingress Classifier.
*  PARAMETERS:
*      field_mask - Ingress Classifier field mask.
*      prty - Ingress Classifier priority.
*      obj - RDPA object handle (output).
*  RETURNS:
*      0 if success, non-zero otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static int add_ic_generic_filter(uint32_t field_mask,
  int prty, bdmf_object_handle *obj)
{
    rdpa_ic_cfg_t cfg = {0};
    bdmf_mattr_handle mattr = 0;
    int rc = 0;

    OMCIPM_LOG_DEBUG("field_mask=%x, prty=%d\n",
      field_mask, prty);

    mattr = bdmf_mattr_alloc(rdpa_ingress_class_drv());
    if (!mattr)
    {
        rc = BDMF_ERR_NOMEM;
        OMCIPM_LOG_ERROR("bdmf_mattr_alloc failed\n");
        goto out1;
    }

    cfg.type = RDPA_IC_TYPE_GENERIC_FILTER;
    cfg.field_mask = field_mask;
    cfg.prty = prty;
    cfg.generic_filter_location = RDPA_ALL_TRAFFIC_RX;

    rc = rdpa_ingress_class_cfg_set(mattr, &cfg);
    rc = (rc != 0) ? rc : bdmf_new_and_set(rdpa_ingress_class_drv(),
      0, mattr, obj);
    if (rc < 0)
    {
        OMCIPM_LOG_ERROR("bdmf_new_and_set(ic) failed, rc=%d\n", rc);
    }

out1:
    if (mattr)
    {
        bdmf_mattr_free(mattr);
    }

    return rc;
}

/*****************************************************************************
*  FUNCTION:  add_ic_flow
*  PURPOSE:   Add RDPA Ingress Classifier flows. For each OMCI filter, add
*             two flows, mc=0 and mc=1.
*  PARAMETERS:
*      ctlP - OMCI EXTPM control block.
*      obj - RDPA object handle.
*      flow_idx - RDPA flow id (output).
*  RETURNS:
*      0 if success, non-zero otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static int add_ic_flow(BCM_OMCI_EXTPM_CTRL *ctlP, bdmf_object_handle *obj,
  UINT64 *flow_idx)
{
    int rc = 0;
    bdmf_object_handle port_obj = {0};
    rdpa_ic_info_t ic_flow = {0};
    bdmf_index ic_flow_idxm0 = 0, ic_flow_idxm1 = 0;

    rc = rdpa_port_get(ctlP->ifName, &port_obj);
    if (rc != 0)
    {
        OMCIPM_LOG_ERROR("rdpa_port_get(%s) failed, rc=%d\n", ctlP->ifName, rc);
        goto out1;
    }

    ic_flow.key.port_ingress_obj = port_obj;
    if (ctlP->filters.vid != (UINT16)OMCI_DONT_CARE)
    {
        ic_flow.key.outer_vid = ctlP->filters.vid;
    }

    if (ctlP->filters.pbit != (UINT8)OMCI_DONT_CARE)
    {
        ic_flow.key.outer_pbits = ctlP->filters.pbit;
    }

    if (ctlP->portType == OMCI_PM_ETHFRAME_PORTTYPE_GEM)
    {
        ic_flow.key.gem_flow = ctlP->physPortId;
    }

    ic_flow.result.action = rdpa_forward_action_skip;

    /* Add flow with mc=1. */
    ic_flow.key.mc = 1;
    rc = rdpa_ingress_class_flow_add(*obj, &ic_flow_idxm1, &ic_flow);

    /* Add flow with mc=0. */
    ic_flow.key.mc = 0;
    rc = (rc != 0) ? rc :
      rdpa_ingress_class_flow_add(*obj, &ic_flow_idxm0, &ic_flow);

    if (rc && (rc != BDMF_ERR_ALREADY))
    {
        OMCIPM_LOG_ERROR("add ic flow error (%d)\n", rc);
    }

out1:
    if (port_obj)
    {
        bdmf_put(port_obj);
    }

    if (rc == 0)
    {
        *flow_idx = 0;
        setHigher32(*flow_idx, (UINT32)ic_flow_idxm1);
        setLower32(*flow_idx, (UINT32)ic_flow_idxm0);
    }
    else
    {
        *flow_idx = (UINT64)OMCI_DONT_CARE;
    }

    OMCIPM_LOG_DEBUG("ifName=%s, flowId0=%u, flowId1=%u, rc=%d\n",
      ctlP->ifName, (UINT32)ic_flow_idxm0, (UINT32)ic_flow_idxm1, rc);

    return rc;
}

/*****************************************************************************
*  FUNCTION:  createEthFrameExtFilterRdpa
*  PURPOSE:   Create RDPA Ingress Classifier flows.
*  PARAMETERS:
*      ctlP - OMCI EXTPM control block.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
BCM_OMCI_PM_STATUS createEthFrameExtFilterRdpa(BCM_OMCI_EXTPM_CTRL *ctlP)
{
    bdmf_object_handle ic_obj = 0;
    uint32_t field_mask = get_ic_fieldmask(&(ctlP->filters),
      isExtPmPortTypeGem(ctlP->portType));
    uint32_t prty = get_ic_prio(&(ctlP->filters));
    bdmf_boolean icAdd = 0;
    UINT64 flowId;
    int rc = 0;

    OMCIPM_LOG_DEBUG("ifName=%s, isDs=%d, prty=%d\n",
      ctlP->ifName, ctlP->isDs, prty);

    /* Create a filter if it does not exist yet. */
    if (is_ic_filter_created(RDPA_IC_TYPE_GENERIC_FILTER, prty,
      &ic_obj) != 1)
    {
        rc = add_ic_generic_filter(field_mask, prty,
          &ic_obj);
        icAdd = (rc == 0) ? 1 : 0;
        if (rc != 0)
        {
            OMCIPM_LOG_ERROR("add_ic_generic_filter() failed, rc=%d\n", rc);
            goto out1;
        }
    }

    rc = add_ic_flow(ctlP, &ic_obj, &flowId);
    if (rc == 0)
    {
        /*
         * Save the flow ID for later Delete and Get operations with
         * better performance. Otherwise rdpa_ingress_class_flow_find()
         * with keys will be used to find the flow ID.
         */
        *(ctlP->handle) = flowId;
    }
    else
    {
        *(ctlP->handle) = (UINT64)OMCI_DONT_CARE;
    }

out1:
    if ((icAdd == 0) && (ic_obj != 0))
    {
        bdmf_put(ic_obj);
    }

    return rdpa_rc_2_pm_sts(rc);
}

/*****************************************************************************
*  FUNCTION:  deleteEthFrameExtFilterRdpa
*  PURPOSE:   Delete RDPA Ingress Classifier flows.
*  PARAMETERS:
*      ctlP - OMCI EXTPM control block.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
BCM_OMCI_PM_STATUS deleteEthFrameExtFilterRdpa(BCM_OMCI_EXTPM_CTRL *ctlP)
{
    bdmf_object_handle ic_obj = 0;
    uint32_t prty = get_ic_prio(&(ctlP->filters));
    UINT32 flowId0 = getLower32(*(ctlP->handle));
    UINT32 flowId1 = getHigher32(*(ctlP->handle));
    bdmf_number nflows = 0;
    int rc0, rc1, rc = 0;

    if (*(ctlP->handle) == (UINT64)OMCI_DONT_CARE)
    {
        OMCIPM_LOG_ERROR("Invalid flow id\n");
        goto out1;
    }

    OMCIPM_LOG_DEBUG("ifName=%s, isDs=%d, prty=%u, flowId0=%u, flowId1=%u\n",
      ctlP->ifName, ctlP->isDs, prty, flowId0, flowId1);

    if (is_ic_filter_created(RDPA_IC_TYPE_GENERIC_FILTER, prty,
      &ic_obj) != 1)
    {
        OMCIPM_LOG_ERROR("is_ic_filter_created() failed\n");
        goto out1;
    }

    /*
     * Delete two ic_flows, mc=0 and mc=1. Attempt both unconditionally so a
     * failure on one does not orphan the other in the RDPA flow table.
     */
    rc0 = rdpa_ingress_class_flow_delete(ic_obj, flowId0);
    rc1 = rdpa_ingress_class_flow_delete(ic_obj, flowId1);
    rc = (rc0 != 0) ? rc0 : rc1;
    if (rc != 0)
    {
        OMCIPM_LOG_ERROR("rdpa_ingress_class_flow_delete() failed, "
          "flowId0=%u (rc=%d), flowId1=%u (rc=%d)\n",
          flowId0, rc0, flowId1, rc1);
        bdmf_put(ic_obj);
        goto out1;
    }

    /* Delete the filter if the flow table is empty. */
    if (rdpa_ingress_class_nflow_get(ic_obj, &nflows) != 0)
    {
        OMCIPM_LOG_ERROR("rdpa_ingress_class_nflow_get() failed; "
          "conservatively keeping ic_obj alive\n");
        nflows = 1;
    }

    if (nflows == 0)
    {
        bdmf_put(ic_obj);
        if (bdmf_destroy(ic_obj) != 0)
        {
            OMCIPM_LOG_ERROR("bdmf_destroy() failed\n");
        }
    }
    else
    {
        bdmf_put(ic_obj);
    }

out1:
    return rdpa_rc_2_pm_sts(rc);
}

/*****************************************************************************
*  FUNCTION:  getRdpaCountersEthFrameExt
*  PURPOSE:   Retrieve statistics from RDPA Ingress Classifier flows.
*  PARAMETERS:
*      ctlP - OMCI EXTPM control block.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
BCM_OMCI_PM_STATUS getEthFrameExtCountersRdpa(BCM_OMCI_EXTPM_CTRL *ctlP)
{
    bdmf_object_handle ic_obj = 0;
    uint32_t prty = get_ic_prio(&(ctlP->filters));
    UINT32 flowId0 = getLower32(*(ctlP->handle));
    UINT32 flowId1 = getHigher32(*(ctlP->handle));
    rdpa_stat_t flow_statm0 = {0}, flow_statm1 = {0};
    PBCM_OMCI_PM_ETHERNET_UPDN_COUNTER64 statP =
      (PBCM_OMCI_PM_ETHERNET_UPDN_COUNTER64)ctlP->counters;
    int rc = 0;

    if (*(ctlP->handle) == (UINT64)OMCI_DONT_CARE)
    {
        OMCIPM_LOG_ERROR("Invalid flow id\n");
        goto out1;
    }

    OMCIPM_LOG_DEBUG("ifName=%s, isDs=%d, prty=%u, flowId0=%u, flowId1=%u\n",
      ctlP->ifName, ctlP->isDs, prty, flowId0, flowId1);

    if (is_ic_filter_created(RDPA_IC_TYPE_GENERIC_FILTER, prty,
      &ic_obj) != 1)
    {
        OMCIPM_LOG_ERROR("is_ic_filter_created() failed, "
          "ifNameP=%s, isDs=%d, prty=%u, flowId0=%u, flowId1=%u\n",
          ctlP->ifName, ctlP->isDs, prty, flowId0, flowId1);
        goto out1;
    }

    /* Get stats from flows with mc=0 and mc=1, and aggregate. */
    rc = rdpa_ingress_class_flow_stat_get(ic_obj, (bdmf_index)flowId1,
      &flow_statm1);
    rc = (rc != 0) ? rc :
      rdpa_ingress_class_flow_stat_get(ic_obj, (bdmf_index)flowId0,
      &flow_statm0);
    if (rc != 0)
    {
        OMCIPM_LOG_ERROR("rdpa_ingress_class_flow_stat_get() failed, "
          "ifNameP=%s, isDs=%d, prty=%u, flowId0=%u, flowId1=%u, rc=%d\n",
          ctlP->ifName, ctlP->isDs, prty, flowId0, flowId1, rc);
    }
    else
    {
        statP->packets = flow_statm0.packets + flow_statm1.packets;
        statP->multicastPackets = flow_statm1.packets;
    }

out1:
    if (ic_obj)
    {
        bdmf_put(ic_obj);
    }

    return rdpa_rc_2_pm_sts(rc);
}

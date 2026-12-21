/*
 *<:copyright-BRCM:2013:proprietary:epon
 *
 *   Copyright (c) 2013 Broadcom 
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
 * :>
 */
////////////////////////////////////////////////////////////////////////////////
/// \file CtcClassification.c
/// \brief China Telecom classification module
///
/// Implement for SFU, and MDU etc.
///
/// For SFU, ONU can do it individually.
///
/// For MDU, it needs to be implemented in the ONU and the switch.
///     When external CPU receives the CTC Classification OAM, it will divide
///     the ctc classification into two parts, one for switch, and another
///     for ONU.
///
///     As ONU can't see the UNIs in the switch and can't delete first vlan and
///     modify the second vlan. External CPU need to add one VLAN and modify the
///     original VLAN's cos(if necessary), then create a new ctc classification
///     rules for ONU based on the what it did on the original packages.
///
///     In order to make the CTC classification interfaces unique, external CPU
///     must use CTC classification format to configure ONU.
///
///     ONU provides APIs for external CPU to enable/disable the VLAN strip, and
///     get the state of the VLAN strip.
///
/// Note: this strip control variable will be global for all ports(ONUs), not a
///       single port, rule.
////////////////////////////////////////////////////////////////////////////////

//generic includes
#include "cms_util.h"
#include "rdpactl_api.h"
#include <string.h>
#include "Teknovus.h"
#include "Build.h"
#include "PortCapability.h"

//base includes
#include "OntConfigDb.h"

//app includes
#include "OamIeee.h"
#include "CtcOnuOam.h"
#include "CtcMLlid.h"
#include "CtcClassification.h"
#include "Ethernet.h"
#include "CtcEthControl.h"
#include "TkPlatform.h"
#include "EponDevInfo.h"
#include <linux/bcm_skb_defines.h>
#include "ethswctl_api.h"
#include "UniConfigDb.h"
#include "VlanUtil_defs.h"

classConfig_t *class_cfg = NULL;
int classCfgInited = 0;
////////////////////////////////////////////////////////////////////////////////
/// NextClause - Get the start of the next cluse
///
/// This function fetches a pointer to the start of the clause following the
/// supplied clause.
///
/// \param cls Clause to jump
///
/// \return
/// Clause after the given clause
////////////////////////////////////////////////////////////////////////////////
static CtcRuleClause *NextClause(CtcRuleClause *cls)
{
    if (cls->field <= CtcRuleFieldL4DestPort)
    {
        return (CtcRuleClause *)(&cls->clause6 + 1);
    }
    else
    {
        return (CtcRuleClause *)(&cls->clause16 + 1);
    }
} // NextClause

////////////////////////////////////////////////////////////////////////////////
/// NextRule - Get the start of the next rule
///
/// This function fetches a pointer to the start of the rule following the
/// supplied rule.
///
/// \param rule Rule to jump
///
/// \return
/// Rule after the given rule
////////////////////////////////////////////////////////////////////////////////
static OamCtcRule *NextRule(OamCtcRule *rule)
{
    return (OamCtcRule *)((U8 *)rule + rule->length + 2);
} // NextRule

Bool is_new_class_entry(U16 flag)
{
    return ((flag & NEW_CLASS_RULES_INDEX_MASK) == NEW_CLASS_RULES_INDEX_FLAG);
}

static int find_class_entry(U32 uni_port, U8 rulePrec, U8 *found_index)
{
    U8 i;

    for (i = 0; i < class_cfg[uni_port].numRules; i++)
    {
        if (class_cfg[uni_port].rule[i].prec == rulePrec)
        {
            *found_index = i;
            return 0;
        }
    }

    return -1;
}

static void move_all_class_entries(int uni_port, U8 index, BOOL forward)
{
    int i;

    if (forward)
    {
        for (i = index; i < class_cfg[uni_port].numRules; i++)
        {
            memcpy(&class_cfg[uni_port].rule[i - 1], &class_cfg[uni_port].rule[i],
                   sizeof(classRule_t));
            memset(&class_cfg[uni_port].rule[i], 0x0, sizeof(classRule_t));
            memcpy(&class_cfg[uni_port].vlan_rules[i - 1], &class_cfg[uni_port].vlan_rules[i],
                   MAX_VLAN_RULES_PER_CLASS_RULE * sizeof(vlan_rule_data));
            memset(&class_cfg[uni_port].vlan_rules[i], 0x0,
                   MAX_VLAN_RULES_PER_CLASS_RULE * sizeof(vlan_rule_data));

            class_cfg[uni_port].flow_id[i - 1] = class_cfg[uni_port].flow_id[i];
            class_cfg[uni_port].flow_id[i] = 0;
        }
    }
    else
    {
        for (i = class_cfg[uni_port].numRules; i > index; i--)
        {
            memcpy(&class_cfg[uni_port].rule[i], &class_cfg[uni_port].rule[i - 1],
                   sizeof(classRule_t));
            memset(&class_cfg[uni_port].rule[i - 1], 0x0, sizeof(classRule_t));
            memcpy(&class_cfg[uni_port].vlan_rules[i], &class_cfg[uni_port].vlan_rules[i - 1],
                   MAX_VLAN_RULES_PER_CLASS_RULE * sizeof(vlan_rule_data));
            memset(&class_cfg[uni_port].vlan_rules[i - 1], 0x0,
                   MAX_VLAN_RULES_PER_CLASS_RULE * sizeof(vlan_rule_data));

            class_cfg[uni_port].flow_id[i] = class_cfg[uni_port].flow_id[i - 1];
            class_cfg[uni_port].flow_id[i - 1] = 0;
        }
    }
}
static void insert_class_entry_at(int uni_port, OamCtcRule *pRule, U8 index,
                                  U16 *newClassRulesIndex)
{
    int i;

    /* Move all entries backward */
    if (index < (MAX_QOS_CLASS_RULES_PER_PORT - 1))
    {
        move_all_class_entries(uni_port, index, FALSE);

        if (pRule->prec == class_cfg[uni_port].rule[index + 1].prec)
            class_cfg[uni_port].rule[index + 1].prec++;
    }

    /* Check precedence conflict */
    for (i = index + 1; i < class_cfg[uni_port].numRules; i++)
    {
        if (i < (MAX_QOS_CLASS_RULES_PER_PORT - 1))
        {
            if (class_cfg[uni_port].rule[i].prec == class_cfg[uni_port].rule[i + 1].prec)
            {
                class_cfg[uni_port].rule[i + 1].prec++;
            }
        }
    }

    /* Update index */
    for (i = class_cfg[uni_port].numRules; i > index; i--)
    {
        if (i < MAX_QOS_CLASS_RULES_PER_PORT)
        {
            newClassRulesIndex[i] = newClassRulesIndex[i - 1];
        }
    }

    if (index < MAX_QOS_CLASS_RULES_PER_PORT)
    {
        newClassRulesIndex[index] = index | NEW_CLASS_RULES_INDEX_FLAG;
    }
}

/* TBD: Use the appropriate data structure for inserting/deleting rules by precedence */
static int get_new_class_entry_index(int uni_port, OamCtcRule *pRule, U8 *add_index,
                                     U16 *newClassRulesIndex)
{
    int i;

    /* If the table is full */
    if (class_cfg[uni_port].numRules >= MAX_QOS_CLASS_RULES_PER_PORT)
    {
        if (pRule->prec > class_cfg[uni_port].rule[class_cfg[uni_port].numRules - 1].prec)
        { /* New entry is lower than lowest entry, we don't add it */
            return -1;
        }
        /* Delete lowest rule */
        if (!is_new_class_entry(newClassRulesIndex[MAX_QOS_CLASS_RULES_PER_PORT - 1]))
        {
            delete_class_rule(uni_port, MAX_QOS_CLASS_RULES_PER_PORT - 1,
                              newClassRulesIndex[MAX_QOS_CLASS_RULES_PER_PORT - 1]);
        }
        class_cfg[uni_port].numRules--;
    }
    if (class_cfg[uni_port].numRules == 0)
    {
        *add_index = 0;
        newClassRulesIndex[0] = NEW_CLASS_RULES_INDEX_FLAG;
    }
    else
    {
        U16 idx = 0;
        for (i = 0; i < class_cfg[uni_port].numRules; i++)
        {
            if (class_cfg[uni_port].rule[i].prec < pRule->prec)
            {
                idx++;
            }
            else
            {
                break;
            }
        }
        /* Insert new rule */
        insert_class_entry_at((int)uni_port, pRule, (U8)idx, newClassRulesIndex);

        if ((class_cfg[uni_port].rule[class_cfg[uni_port].numRules].prec == 0) &&
            (idx != class_cfg[uni_port].numRules))
        { /* Delete lowest rule */
            if (!is_new_class_entry(newClassRulesIndex[class_cfg[uni_port].numRules]))
            {
                delete_class_rule(uni_port, class_cfg[uni_port].numRules,
                                  newClassRulesIndex[class_cfg[uni_port].numRules]);
            }
            class_cfg[uni_port].numRules--;
        }

        *add_index = (U8)idx;
    }

    class_cfg[uni_port].numRules++;

    EponSdkDebug("uni_port = %d, rulePrec = %d, add_index = %d", uni_port, pRule->prec, *add_index);
    return 0;
}

void flush_dirty_class_rules(int uni_port, U16 *newClassRulesIndex)
{
    int i;

    for (i = class_cfg[uni_port].numRules - 1; i >= 0; i--)
    {
        if (is_new_class_entry(newClassRulesIndex[i]))
            continue;
        if (newClassRulesIndex[i] != i)
        { /* Delete it then re-add it later*/
            delete_class_rule(uni_port, i, newClassRulesIndex[i]);
            newClassRulesIndex[i] |= NEW_CLASS_RULES_INDEX_FLAG;
        }
    }
}

////////////////////////////////////////////////////////////////////////////////
/// CtcClassificationInit - Initialize CTC Classification module
///
/// This function initialize the CTC Classification module on
/// all of the user ports.
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
//extern
void CtcClassificationInit(void)
{
    if (!classCfgInited)
    {
        class_cfg = (classConfig_t *)calloc(EponDevUniPortNum, sizeof(classConfig_t));
        if (class_cfg == NULL)
        {
            EponSdkError("no memory for class_cfg!\n");
            return;
        }

        classCfgInited = 1;
    }

    if (EponDevGetOnuType() == EponOnuSfu)
    {
        CtcQosPriMapInit();
    }
} // CtcClassificationInit

////////////////////////////////////////////////////////////////////////////////
/// CtcRuleFind - Find if the rule has been installed.
///
/// This function find if teh rule has been installed.
///
/// \param port Ethernet port number
/// \param rule The rule to find
///
/// \return
/// TRUE: Installed; or FALSE;
////////////////////////////////////////////////////////////////////////////////
static Bool CtcRuleFind(TkOnuEthPort port, OamCtcRule *pRule)
{
    U8 ruleIndex;

    for (ruleIndex = 0; ruleIndex < class_cfg[port].numRules; ruleIndex++)
    {
        U8 *ruleStart = (U8 *)&class_cfg[port].rule[ruleIndex];

        if (memcmp((void *)ruleStart, (void *)pRule, sizeof(OamCtcRuleNoClause)) == 0)
        {
            U8 cIndex;
            CtcRuleField *pField = (CtcRuleField *)pRule->clause;

            for (cIndex = 0; cIndex < pRule->numClause; cIndex++)
            {
                U8 *clause = (U8 *)&class_cfg[port].rule[ruleIndex].clause[cIndex];

                if (*pField <= CtcRuleFieldL4DestPort)
                {
                    if (memcmp((void *)pField, (void *)clause, sizeof(CtcRuleClause6)) != 0)
                    {
                        return FALSE;
                    }
                    pField = pField + sizeof(CtcRuleClause6);
                }
                else
                {
                    if (memcmp((void *)pField, (void *)clause, sizeof(CtcRuleClause16)) != 0)
                    {
                        return FALSE;
                    }
                    pField = pField + sizeof(CtcRuleClause16);
                }
            }

            EponSdkDebug("ctc find rule:%u installed already", ruleIndex);
            return TRUE;
        }
    }

    return FALSE;
} // CtcRuleFind

////////////////////////////////////////////////////////////////////////////////
/// CtcClassificationAdd - Add the CTC classification rules
///
/// This function processes a CTC classification add action.  Processing
/// includes validation of the rules and install them into the hardware.
///
/// \param port    Ethernet port number
/// \param ctcRule Pointer to the CTC Rule
///
/// \return
/// return code
////////////////////////////////////////////////////////////////////////////////
//extern
CtcRuleRetCode CtcClassificationAdd(TkOnuEthPort uni_port, OamCtcTlvClassMarking *pClass)
{
    int i, j;
    CtcRuleOp op;
    CtcRuleClause *pClause;
    OamCtcRule *pRuleTmp, *pRule = pClass->rule;
    U16 newClassRulesIndex[MAX_CLASS_RULES_PER_PORT] = {0};
    int etherTypeFilter;

    EponSdkDebug("uni_port = %d, numRules = %d", uni_port, pClass->numRules);

    if (!classCfgInited)
    {
        EponSdkError("class_cfg not inited");
        return CtcRuleRetCodeNoResource;
    }

    if (uni_port >= EponDevUniPortNum)
    {
        EponSdkError("port out of bounds:(%d).", uni_port);
        return CtcRuleRetCodeNoResource;
    }

    if (pClass->numRules > MAX_CLASS_RULES_PER_PORT)
    {
        EponSdkError("numRules %d out of bounds, max:%d", pClass->numRules, MAX_CLASS_RULES_PER_PORT);
        return CtcRuleRetCodeBadParameters;
    }

    /* Validate if we can support the given rules */
    pRuleTmp = pRule;
    for (i = 0; i < pClass->numRules; i++)
    {

        if (((U8 *)pRuleTmp + sizeof(OamCtcRuleNoClause) > (U8 *)pClass + 0x80) ||
             ((U8 *)pRuleTmp + pRuleTmp->length + 2 > (U8 *)pClass + 0x80))
        {
            EponSdkError("Rule %d length %d exceeds OAM container bounds", i, pRuleTmp->length);
            return CtcRuleRetCodeBadParameters;
        }

        etherTypeFilter = -1;
        if (pRuleTmp->queueMapped > 7)
        {
            EponSdkError("Rule %d Given Dest Queue is out of bounds", i);
            return CtcRuleRetCodeBadParameters;
        }

        if (!PRECEDENCE_IN_RANGE(pRuleTmp->prec))
        {
            EponSdkError("Rule %d Given precedence is out of bounds", i);
            return CtcRuleRetCodeBadParameters;
        }

        if (pRuleTmp->numClause > MAX_CLAUSES_PER_RULE)
        {
            EponSdkError("Clause number %d is out of bounds, max:%d supported", pRuleTmp->numClause,
                         MAX_CLAUSES_PER_RULE);
            return CtcRuleRetCodeBadParameters;
        }

        EponSdkDebug("Rule %d: prec = %d, len = 0x%x, queue = %d, pri = %d, numClause = %d", i,
                     pRuleTmp->prec, pRuleTmp->length, pRuleTmp->queueMapped, pRuleTmp->pri,
                     pRuleTmp->numClause);

        pClause = (CtcRuleClause *)pRuleTmp->clause;

        for (j = 0; j < pRuleTmp->numClause; j++)
        {
            EponSdkDebug("field = %d", pClause->field);
            if (classClauseValidate(pClause, &etherTypeFilter) != CtcRuleRetCodeOk)
                return CtcRuleRetCodeBadParameters;

            if (pClause->field <= CtcRuleFieldL4DestPort)
            {
                op = pClause->clause6.op;
            }
            else
            {
                op = pClause->clause16.op;
            }
            EponSdkDebug("op = %d", op);
            if (op != CtcRuleOpEqual)
            {
                EponSdkError("Only OpEqual is supported right now");
                return CtcRuleRetCodeBadParameters;
            }

            pClause = NextClause(pClause);
        }

        pRuleTmp = NextRule(pRuleTmp);
    }

    /* Init the result array */
    for (j = 0; j < class_cfg[uni_port].numRules; j++)
    {
        newClassRulesIndex[j] = j;
    }

    /* Configure the rules */
    for (i = 0; i < pClass->numRules; i++)
    {
        U8 add_index;

        /* check whether the rule installed already */
        if (CtcRuleFind(uni_port, pRule))
            continue;

        if (get_new_class_entry_index(uni_port, pRule, &add_index, newClassRulesIndex) == 0)
        {
            memcpy((void *)&class_cfg[uni_port].rule[add_index], pRule, sizeof(OamCtcRuleNoClause));
            pClause = (CtcRuleClause *)pRule->clause;
            for (j = 0; j < pRule->numClause; j++)
            {
                if (pClause->field <= CtcRuleFieldL4DestPort)
                {
                    class_cfg[uni_port].rule[add_index].clause[j].clause6 = pClause->clause6;
                }
                else
                {
                    class_cfg[uni_port].rule[add_index].clause[j].clause16 = pClause->clause16;
                }
                pClause = NextClause(pClause);
            }
            pRule = NextRule(pRule);
        }
    }

    /* Delete all changed items from RDPA */
    flush_dirty_class_rules(uni_port, newClassRulesIndex);

    /* Update RDPA data */
    update_class_rules(uni_port, newClassRulesIndex);
    flush_flows(uni_port);

    return CtcRuleRetCodeOk;
} // CtcClassificationAdd

////////////////////////////////////////////////////////////////////////////////
/// CtcClassificationDel - Delete CTC Classification rules
///
/// This function processes a CTC classification delete action.  A delete action
/// consists of a list of precedences to delete.  The format is first validated
/// and then the rules at each precedence level listed are deleted.
///
/// \param port     Ethernet port number
/// \param ctcRule  Pointer to the CTC Rule
///
/// \return
/// return code
///////////////////////////////////////////////////////////////////////////////
//extern
CtcRuleRetCode CtcClassificationDel(TkOnuEthPort uni_port, CtcTlvClassMarkingDelete BULK *pClass)
{
    int i, j;
    U16 newClassRulesIndex[MAX_CLASS_RULES_PER_PORT] = {0};

    EponSdkDebug("uni_port = %d, numPrec = %d", uni_port, pClass->numPrec);

    if (!classCfgInited)
    {
        EponSdkError("class_cfg not inited");
        return CtcRuleRetCodeNoResource;
    }

    if (uni_port >= EponDevUniPortNum)
    {
        EponSdkError("port out of bounds:(%d).", uni_port);
        return CtcRuleRetCodeNoResource;
    }

    if (pClass->numPrec > MAX_CLASS_RULES_PER_PORT)
    {
        EponSdkError("numPrec out of bounds:(%d).", pClass->numPrec);
        return CtcRuleRetCodeNoResource;
    }

    /* Init the result array */
    for (j = 0; j < class_cfg[uni_port].numRules; j++)
    {
        newClassRulesIndex[j] = j;
    }

    for (i = 0; i < pClass->numPrec; i++)
    {
        U8 found_index;
        if (find_class_entry(uni_port, pClass->precToDelete[i], &found_index) == 0)
        {
            EponSdkDebug("found_index = %d", found_index);
            delete_class_rule(uni_port, found_index, newClassRulesIndex[found_index]);
            move_all_class_entries(uni_port, found_index + 1, TRUE);

            /* Update index */
            for (j = found_index; (j + 1) < class_cfg[uni_port].numRules; j++)
            {
                newClassRulesIndex[j] = newClassRulesIndex[j + 1];
            }
            class_cfg[uni_port].numRules--;
        }
    }

    /* Delete all changed items from RDPA/TC rules */
    flush_dirty_class_rules(uni_port, newClassRulesIndex);

    /* Update RDPA/TC rules */
    update_class_rules(uni_port, newClassRulesIndex);
    flush_flows(uni_port);

    return CtcRuleRetCodeOk;
} // CtcClassificationDel

////////////////////////////////////////////////////////////////////////////////
/// CtcClassificationClr - Delete all rules for port
///
/// This function deletes all rules at all precedence levels for a given port.
///
/// \param port Ethernet port number
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
//extern
void CtcClassificationClr(TkOnuEthPort uni_port)
{
    int i;

    if (!classCfgInited)
    {
        EponSdkError("class_cfg not inited");
        return;
    }

    if (uni_port >= EponDevUniPortNum)
    {
        EponSdkError("port out of bounds:(%d).", uni_port);
        return;
    }

    EponSdkDebug("uni_port = %d, numRules = %d", uni_port, class_cfg[uni_port].numRules);

    for (i = class_cfg[uni_port].numRules - 1; i >= 0; i--)
    {
        delete_class_rule(uni_port, i, i);
        class_cfg[uni_port].numRules--;
    }
    flush_flows(uni_port);

} // CtcClassificationClr

////////////////////////////////////////////////////////////////////////////////
/// CtcClassificationGet - Process CTC classification get request
///
/// This function fills a CTC get request response with the current CTC rule
/// set.  It returns the number of bytes that have been added to the TLV.  If no
/// rules have been allocated the response will be empty save the action and the
/// rule count.
///
/// \param port     Ethernet port number
/// \param ctcRule  Pointer to the CTC Rule
///
/// \return
/// Size of TLV in bytes
////////////////////////////////////////////////////////////////////////////////
//extern
OamVarContainer *CtcClassificationGet(TkOnuEthPort uni_port, OamVarContainer *cont)
{
    int i, j;
    CtcRuleClause *pClause;
    OamCtcTlvClassMarking *pClass = (OamCtcTlvClassMarking *)&(cont->value[0]);
    OamCtcRule *pRule = (OamCtcRule *)pClass->rule;

    if (!classCfgInited)
    {
        EponSdkError("class_cfg not inited");
        cont->length = OamVarErrActNoResources;
        return cont;
    }

    if (uni_port >= EponDevUniPortNum)
    {
        EponSdkError("port out of bounds:(%d).", uni_port);
        cont->length = OamVarErrActNoResources;
        return cont;
    }

    EponSdkDebug("uni_port = %d, numRules = %d", uni_port, class_cfg[uni_port].numRules);

    pClass->action = OamCtcClassRuleList;
    pClass->numRules = 0;
    cont->length = 2;

    for (i = 0; i < class_cfg[uni_port].numRules; i++)
    {
        if ((cont->length + class_cfg[uni_port].rule[i].length + 2) >= 128)
        {
            StreamSkip(&oamParser.reply, OamContSize((OamVarContainer *)oamParser.reply.cur));
            cont = OamCtcNextCont(cont);
            pClass = (OamCtcTlvClassMarking *)&(cont->value[0]);
            pRule = (OamCtcRule *)pClass->rule;
            pClass->action = OamCtcClassRuleList;
            pClass->numRules = 0;
            cont->length = 2;
        }

        pClass->numRules++;
        memcpy((void *)pRule, (void *)&class_cfg[uni_port].rule[i], sizeof(OamCtcRuleNoClause));

        pClause = (CtcRuleClause *)pRule->clause;
        for (j = 0; j < pRule->numClause; j++)
        {
            if (class_cfg[uni_port].rule[i].clause[j].field <= CtcRuleFieldL4DestPort)
            {
                memcpy((void *)pClause, (void *)&class_cfg[uni_port].rule[i].clause[j].clause6,
                       sizeof(CtcRuleClause6));
            }
            else
            {
                memcpy((void *)pClause, (void *)&class_cfg[uni_port].rule[i].clause[j].clause16,
                       sizeof(CtcRuleClause16));
            }
            pClause = NextClause(pClause);
        }
        cont->length += class_cfg[uni_port].rule[i].length + 2;
        pRule = NextRule(pRule);
    }

    return cont;
}
// CtcClassificationGet

////////////////////////////////////////////////////////////////////////////////
/// CtcClassificationLinkRuleClr - Delete all rules of the link
///
/// This function deletes all rules of the link.
///
/// \param link  link number
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
//extern
void CtcClassificationLinkRuleClr(LinkIndex link)
{
} // CtcClassificationLinkRuleClr

////////////////////////////////////////////////////////////////////////////////
/// CtcClassificationAdjust - Adjust all rules installed
///
/// This function recalculates the rule queue for all rules, and deletes the
/// old rules, then install new rules.
///
/// \param None
///
/// \return
/// None
////////////////////////////////////////////////////////////////////////////////
//extern
void CtcClassificationAdjust(void)
{
} // CtcClassificationAdjust

////////////////////////////////////////////////////////////////////////////////
/// CtcClassificationClrAllRules - clera all rules except the default rule
///
/// This function clears all the rules configured on the ONU.
///
/// \param NONE
///
/// \return
/// NONE
////////////////////////////////////////////////////////////////////////////////
//extern
void CtcClassificationClrAllRules(void)
{
    TkOnuEthPort portIdx;

    for (portIdx = 0; portIdx < UniCfgDbGetActivePortCount(); portIdx++)
    {
        CtcClassificationClr(portIdx);
    }
} // CtcClassificationClrAllRules

// End of file CtcClassification.c

/***********************************************************************
 *
 *
<:copyright-BRCM:2019:proprietary:standard

   Copyright (c) 2019 Broadcom
   All Rights Reserved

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

/*!\file vlan_hal.c
 * \brief Broadcom implementation of the (RDK) VLAN HAL.
 */


#include <linux/version.h>
#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <dirent.h>

#include "bcm_ulog.h"
#include "genutil_validate.h"

#include "vlan_hal.h"  // RDK VLAN HAL header file

#define VLAN_CMD_STR_LEN  128
#define VLAN_BUF_STR_LEN  512
#define VLAN_PATH_STR_LEN 1024
#define LINE_BUF_STR_LEN  128
#define GROUP_EXIST       0
#define GROUP_NOT_EXIST   1
#define VIF_EXIST      0
#define VIF_NOT_EXIST  1

vlan_vlanidconfiguration_t *gpvlan_Config_Head = NULL;

static int is_valid_name(const char *name)
{
    if (genutil_validateIfname(name))
    {
        return 1;
    }
    return 0;
}

/** Convert vlanid in string form to signed integer. */
static int string_to_vlanid(const char *str)
{
   unsigned long int vlanid_long;
   int vlanid;
   char *endPtr=NULL;

   // use strtoul so we can also convert hex strings.
   vlanid_long = strtoul(str, &endPtr, 0);
   if (*endPtr != '\0')
   {
      // There was some invalid characters in str, causing conversion to
      // end before the end of the str was reached.
      return -1;
   }

   // Should we also check for valid range? 0-4095?  or 2-4094?
   vlanid = (int) vlanid_long;
   return vlanid;
}

//This HAL is used to creat an new vlan group, and assig default vlanID.
int vlan_hal_addGroup(const char *groupName, const char *default_vlanID)
{
    int vlanID=-1;  // -1 meaning it was not specified
    char cmdStr[VLAN_CMD_STR_LEN] = {0};
    int rv;

    /* Prevalidation for received params */
    if (groupName == NULL)
    {
        bcmuLog_error("groupName is NULL!");
        return RETURN_ERR;
    }
    if (!is_valid_name(groupName))
    {
        bcmuLog_error("Invalid groupName!");
        return RETURN_ERR;
    }
    bcmuLog_notice("groupName=%s", groupName);

    /*
     * Check whether group existing or not. if existing neglet the system
     * calls without error
     */
    if(_is_this_group_available_in_linux_bridge((char *) groupName ) == GROUP_EXIST )
    {
        bcmuLog_error("Already Exists. Grp Name[%s]", groupName );
        return RETURN_OK;
    }

    /*
     * If valid default_vlanid received means we need to store that ID and
     * corresponding group into global link
     */
    if (default_vlanID != NULL)
    {
        bcmuLog_notice("default_vlanID=%s", default_vlanID);
        vlanID = string_to_vlanid(default_vlanID);
        if (vlanID == -1)
        {
            bcmuLog_error("conversion of %s failed", default_vlanID);
            return RETURN_ERR;
        }
        else
        {
            /* insert the default VLANID with groupname into link */
            bcmuLog_debug("start insert_VLAN_ConfigEntry\n");
            if(insert_VLAN_ConfigEntry((char *)groupName, (char *)default_vlanID) != RETURN_OK)
            {
                bcmuLog_error("insert VLAN Config Entry failed");
                return RETURN_ERR;
            }
        }
    }

    /* Check OK, start to add new group on bridge */
    snprintf(cmdStr, sizeof(cmdStr), "brctl addbr %s", groupName);
    rv = system(cmdStr);
    if (rv != 0)
    {
        bcmuLog_error("exec of %s failed, rv=%d", cmdStr, rv);
        return RETURN_ERR;
    }

    return RETURN_OK;
}

//This HAL is used to delete existing vlan group, and delete correspond interface association.
int vlan_hal_delGroup(const char *groupName)
{
    char cmdStr[VLAN_CMD_STR_LEN] = {0};
    int rv;

    /* Prevalidation for received params */
    if (groupName == NULL)
    {
        bcmuLog_error("groupName is NULL!");
        return RETURN_ERR;
    }
    if (!is_valid_name(groupName))
    {
        bcmuLog_error("Invalid groupName!");
        return RETURN_ERR;
    }
    bcmuLog_notice("groupName=%s", groupName);

    /* Check whether group existing or not */
    if(_is_this_group_available_in_linux_bridge((char *) groupName ) == GROUP_NOT_EXIST )
    {
        return RETURN_OK;
    }

    /* Remove bridge interfaces from the group */
    if( vlan_hal_delete_all_Interfaces(groupName) != RETURN_OK)
    {
        bcmuLog_error("Fail to delete all interfaces from group %s", groupName);
        return RETURN_ERR;
    }

    /* Set the group as down state */
    snprintf(cmdStr, sizeof(cmdStr), "ip link set %s down", groupName);
    rv = system(cmdStr);
    if (rv != 0)
    {
        bcmuLog_error("exec of %s failed, rv=%d", cmdStr, rv);
        return RETURN_ERR;
    }

    /* Delete the group */
    memset( cmdStr, 0, sizeof( cmdStr ));
    snprintf(cmdStr, sizeof(cmdStr), "brctl delbr %s", groupName);
    rv = system(cmdStr);
    if (rv != 0)
    {
        bcmuLog_error("exec of %s failed, rv=%d", cmdStr, rv);
        return RETURN_ERR;
    }

    /* Delete Group Entry from Link */
    bcmuLog_debug("start delete_VLAN_ConfigEntry");
    if(delete_VLAN_ConfigEntry( (char *)groupName ) != RETURN_OK)
    {
        bcmuLog_error("delete VLAN Config Entry failed");
        return RETURN_ERR;
    }

    return RETURN_OK;
}

//This HAL is used to add interface to existing vlan group, and assign the vlanID.
int vlan_hal_addInterface(const char *groupName, const char *ifName, const char *vlanID)
{
    char cmdStr[VLAN_CMD_STR_LEN] = {0};
    char TempvlanID[VLAN_HAL_MAX_VLANID_TEXT_LENGTH]= { 0 };
    int rv;

    /* Prevalidation for received params */
    if( ( groupName == NULL )|| ( ifName == NULL ) )
    {
        bcmuLog_error("groupName/ifName is NULL!");
        return RETURN_ERR;
    }

    if (!is_valid_name(groupName) || !is_valid_name(ifName))
    {
        bcmuLog_error("Invalid groupName or ifName!");
        return RETURN_ERR;
    }

    if (vlanID != NULL && (string_to_vlanid(vlanID) == -1))
    {
        bcmuLog_error("Invalid vlanID!");
        return RETURN_ERR;
    }

    /* Check whether group existing or not */
    if( _is_this_group_available_in_linux_bridge((char *) groupName ) == GROUP_NOT_EXIST )
    {
        bcmuLog_error("Not Exists. Grp Name[%s]", groupName );
        return RETURN_ERR;
    }

    /*
    * If invalid vlanid received means we need to get the vlanid for
    * corresponding groupname from global link. Otherwise use received vlanid
    * further
    */
    if( vlanID == NULL )
    {
        /* get the default VLANID based on groupname from link */
        if ( get_vlanId_for_GroupName(groupName,TempvlanID) == RETURN_ERR )
        {
            bcmuLog_error(" VLANID Not Exists in Link. Grp Name[%s] Inf Name[%s]",
                            groupName,ifName );
            return RETURN_ERR;
        }
    }
    else
        strncpy( TempvlanID, vlanID, sizeof( TempvlanID ) - 1 );

    /*
    * Check whether interface existing or not. if existing neglet the system
    * calls without error. Because linux doesn't allow duplicate entry in
    * between bridge
    */
    if ( _is_this_interface_available_in_linux_bridge((char *) ifName,(char *) TempvlanID )  == VIF_EXIST )
    {
        bcmuLog_error(" Inf Already Exists. Inf Name[%s] VlanID[%s]",
                        ifName,TempvlanID );
        return RETURN_OK;
    }
    /* Add new device interface into bridge by vconfig*/
    snprintf(cmdStr, sizeof(cmdStr), "vconfig add %s %s; brctl addif %s %s.%s",
             ifName, TempvlanID, groupName,ifName,TempvlanID);

    rv = system(cmdStr);
    if (rv != 0)
    {
        bcmuLog_error("exec of %s failed, rv=%d", cmdStr, rv);
        return RETURN_ERR;
    }

    return RETURN_OK;
}


//This HAL is used to deassociate existing interface from group.
int vlan_hal_delInterface(const char *groupName, const char *ifName, const char *vlanID)
{
    char cmdStr[VLAN_CMD_STR_LEN] = { 0 };
    char TempvlanID[VLAN_HAL_MAX_VLANID_TEXT_LENGTH]= { 0 };
    int rv;

    /* Prevalidation for received params */
    if( ( groupName == NULL )|| ( ifName == NULL ) )
    {
        bcmuLog_error("groupName or ifName is NULL!");
        return RETURN_ERR;
    }

    if (!is_valid_name(groupName) || !is_valid_name(ifName))
    {
        bcmuLog_error("Invalid groupName or ifName!");
        return RETURN_ERR;
    }

    if (vlanID != NULL && (string_to_vlanid(vlanID) == -1))
    {
        bcmuLog_error("Invalid vlanID!");
        return RETURN_ERR;
    }

    /* Check whether group existing or not */
    if(_is_this_group_available_in_linux_bridge((char *) groupName ) == GROUP_NOT_EXIST )
    {
        bcmuLog_error("Not Exists. Grp Name[%s]", groupName );
        return RETURN_ERR;
    }

    /* Check the vlanID params */
    if( vlanID == NULL )
    {
        /* get the default VLANID based on groupname from link */
        if ( get_vlanId_for_GroupName(groupName,TempvlanID) == RETURN_ERR)
        {
            bcmuLog_error("VLANID Not Exists in Link. Grp Name[%s] Inf Name[%s]",
                    groupName, ifName );
            return RETURN_ERR;
        }
    }
    else
        strncpy( TempvlanID, vlanID, sizeof( TempvlanID ) - 1 );

    /* Check whether group and interface existing or not */
    if ( _is_this_interface_available_in_given_linux_bridge((char *) ifName, (char *) groupName,(char *) TempvlanID )
         == VIF_NOT_EXIST )
    {
        bcmuLog_debug("Inf Not Exists. Grp Name[%s] Inf Name[%s] VlanID[%s]",
                groupName, ifName, TempvlanID );
        return RETURN_OK;
    }

    /* Delete already existing device interface from bridge */
    memset(cmdStr, 0, sizeof(cmdStr));
    snprintf(cmdStr, sizeof(cmdStr), "brctl delif %s %s.%s",
             groupName, ifName, TempvlanID);
    rv = system(cmdStr);
    if (rv != 0)
    {
        bcmuLog_error("exec of %s failed, rv=%d", cmdStr, rv);
        return RETURN_ERR;
    }

    memset(cmdStr, 0, sizeof(cmdStr));
    snprintf(cmdStr, sizeof(cmdStr), "vconfig rem %s.%s", ifName, TempvlanID);
    rv = system(cmdStr);
    if (rv != 0)
    {
        bcmuLog_error("exec of %s failed, rv=%d", cmdStr, rv);
        return RETURN_ERR;
    }

    return RETURN_OK;
}

//This HAL is used to deassociate all existing interface from group.
int vlan_hal_delete_all_Interfaces(const char *groupName)
{
    char cmdStr[VLAN_CMD_STR_LEN] = { 0 };
    char buf[VLAN_BUF_STR_LEN] = {0};
    char *delim = "\n";
    char *pch, *last = NULL;

    /* Prevalidation for received params */
    if( groupName == NULL)
    {
        bcmuLog_error("groupName is NULL!");
        return RETURN_ERR;
    }

    if (!is_valid_name(groupName))
    {
        bcmuLog_error("Invalid groupName!");
        return RETURN_ERR;
    }

    snprintf(cmdStr, sizeof(cmdStr), "ls /sys/devices/virtual/net/%s/brif", groupName);
    _get_shell_outputbuffer(cmdStr, buf, sizeof(buf));

    pch = strtok_r(buf, delim, &last);
    while (pch != NULL)
    {
        char ifName[VLAN_HAL_MAX_INTERFACE_NAME_TEXT_LENGTH] = { 0 };
        char vlanID[VLAN_HAL_MAX_VLANID_TEXT_LENGTH]          = { 0 };

        /* Split out interface name and vlanid */
        sscanf(pch,"%[^.].%s",ifName,vlanID);

        /* Delete interface corresponding group */
        if( vlan_hal_delInterface( groupName, ifName, vlanID ) != RETURN_OK )
        {
            bcmuLog_error("Fail to delete interface %s.%s from group %s",
                           ifName, vlanID, groupName);
            return RETURN_ERR;
        }
        pch = strtok_r(NULL, delim, &last);
    }

    return RETURN_OK;
}

//This HAL utility is used identify given bridge available in linux bridge
int _is_this_group_available_in_linux_bridge(char * br_name)
{
    char path[LINE_BUF_STR_LEN] = {0};

    /* Prevalidation for received params */
    if( br_name == NULL )
    {
        bcmuLog_error("br_name is NULL!");
        return 0;
    }

    snprintf(path, sizeof(path), "/sys/devices/virtual/net/%s/bridge", br_name);
    bcmuLog_debug("file to check: %s", path);
    if (access(path, F_OK) == 0)
    {
        return GROUP_EXIST;
    }
    else
    {
        return GROUP_NOT_EXIST;
    }
}

//This HAL utility is used identify given interface available in anyone of linux bridge
int _is_this_interface_available_in_linux_bridge(char * if_name, char *vlanID)
{
    char path[LINE_BUF_STR_LEN] = {0};

    /* Prevalidation for received params */
    if(( if_name == NULL ) || (vlanID == NULL))
    {
        bcmuLog_error("if_name or vlanID is NULL!");
        return 0;
    }

    snprintf(path, sizeof(path), "/sys/devices/virtual/net/%s.%s", if_name, vlanID);
    bcmuLog_debug("file to check: %s", path);
    if (access(path, F_OK) == 0)
    {
        return VIF_EXIST;
    }
    else
    {
        return VIF_NOT_EXIST;
    }
}

//This HAL utility is used identify given interface available in given bridge
int _is_this_interface_available_in_given_linux_bridge(char * if_name, char * br_name,char *vlanID)
{
    char path[LINE_BUF_STR_LEN] = {0};

    /* Prevalidation for received params */
    if(( if_name == NULL ) || ( br_name == NULL ) ||
       ( vlanID == NULL ))
    {
        bcmuLog_error("if_name, vlanID or br_name is NULL!");
        return 0;
    }

    snprintf(path, sizeof(path), "/sys/devices/virtual/net/%s/brif/%s.%s", br_name, if_name, vlanID);
    bcmuLog_debug("file to check: %s", path);
    if (access(path, F_OK) == 0)
    {
        return VIF_EXIST;
    }
    else
    {
        return VIF_NOT_EXIST;
    }
}

//This HAL is used dump the group setting
int vlan_hal_printGroup(const char *groupName)
{
    char cmdStr[VLAN_CMD_STR_LEN];
    int rv;

    /* Prevalidation for received params */
    if( groupName == NULL )
    {
        bcmuLog_error("Invalid groupName");
        return RETURN_ERR;
    }

    if (!is_valid_name(groupName))
    {
        bcmuLog_error("Invalid groupName!");
        return RETURN_ERR;
    }

    memset(cmdStr,0,sizeof(cmdStr));
    snprintf(cmdStr, sizeof(cmdStr), "brctl show %s", groupName);

    rv = system(cmdStr);
    if (rv != 0)
    {
        bcmuLog_error("exec of %s failed, rv=%d", cmdStr, rv);
        return RETURN_ERR;
    }

    return RETURN_OK;
}

//This HAL is used dump all group setting.
int vlan_hal_printAllGroup( void )
{
    char cmdStr[VLAN_CMD_STR_LEN];
    int rv;

    memset(cmdStr,0,sizeof(cmdStr));
    snprintf(cmdStr, sizeof(cmdStr), "brctl show");

    rv = system(cmdStr);
    if (rv != 0)
    {
        bcmuLog_error("exec of %s failed, rv=%d", cmdStr, rv);
        return RETURN_ERR;
    }

    return RETURN_OK;
}

//This HAL utility is used get the VLAN ID for corresponding Group Name from link
int get_vlanId_for_GroupName(const char *groupName, char *vlanID)
{
    vlan_vlanidconfiguration_t *pvlan_Config_temp = NULL;
    BOOL vidFound = FALSE;

    if( ( groupName == NULL ) || ( vlanID == NULL ) )
    {
        bcmuLog_error("Invalid groupName/vlanID");
        return RETURN_ERR;
    }

    /* Assign the Head Configuration into pre and curr Configuration */
    pvlan_Config_temp = gpvlan_Config_Head;

    /* Traverse the link while getting corresponding link */
    while( pvlan_Config_temp != NULL )
    {
        /*
         * Find and Copy the VLANID for corresponding group then break the loop
         */
        if( strcmp( pvlan_Config_temp->groupName, groupName ) == 0 )
        {
          memcpy( vlanID, pvlan_Config_temp->vlanID, sizeof( pvlan_Config_temp->vlanID ) - 1 );
          vidFound = TRUE;
          break;
        }
        pvlan_Config_temp = pvlan_Config_temp->nextlink;
    }

    /*
     * If VLANID found case need to return success otherwise return error
     */
    if( vidFound )
        return RETURN_OK;
    else
        return RETURN_ERR;
}

//This HAL utility is used list all VLAN ID for corresponding Group Name from link
int print_all_vlanId_Configuration(void)
{
    vlan_vlanidconfiguration_t *pvlan_Config_temp = NULL;

    /* Assign the Head Configuration into pre and curr Configuration */
    pvlan_Config_temp = gpvlan_Config_Head;

    printf("-----------------------------------\n");
    printf("  GroupName	|	VLANID     |\n");
    printf("-----------------------------------\n");

    /* Traverse the full link to print vlan configuration */
    while( NULL != pvlan_Config_temp )
    {
        printf("  [%s]	|	[%s]\n", pvlan_Config_temp->groupName, pvlan_Config_temp->vlanID );
        pvlan_Config_temp = pvlan_Config_temp->nextlink;
    }

    return RETURN_OK;
}

//This HAL utility is used to execute and get the buffer from shell output based on given command
void _get_shell_outputbuffer(char * cmd, char * out, int len)
{
    FILE * fp;
    char   buf[VLAN_BUF_STR_LEN] = { 0 };

    fp = popen(cmd, "r");

    if (fp)
    {
        char line_buff[LINE_BUF_STR_LEN] = { 0 };

        while( fgets(line_buff, sizeof(line_buff), fp) != NULL )
        {
            if( (strlen(buf) + strlen(line_buff)) < VLAN_BUF_STR_LEN )
                strcat( buf, line_buff );
            else
                bcmuLog_error("shell output overflow");
        }

        strncpy( out, buf, len - 1 );
        pclose(fp);
    }
}

//This HAL utility is used store the VLAN ID, Group Name configuration into link
int insert_VLAN_ConfigEntry(char *groupName, char *vlanID)
{
    vlan_vlanidconfiguration_t *pvlan_Config_Temp = NULL;

    if( ( groupName == NULL ) || ( vlanID == NULL ) )
    {
        bcmuLog_error("groupName or vlanID is NULL!");
        return RETURN_ERR;
    }

    /* Allocate memory for VLAN Config Struct */
    pvlan_Config_Temp = ( vlan_vlanidconfiguration_t* )malloc( sizeof( vlan_vlanidconfiguration_t ) );

    if( pvlan_Config_Temp == NULL )
    {
        bcmuLog_error("pvlan_Config_Temp Memory Allocate Fails");
        return RETURN_ERR;
    }

    memset( pvlan_Config_Temp, 0, sizeof( vlan_vlanidconfiguration_t ) );
    strncpy( pvlan_Config_Temp->groupName, groupName, sizeof( pvlan_Config_Temp->groupName ) - 1 );
    strncpy( pvlan_Config_Temp->vlanID, vlanID, sizeof( pvlan_Config_Temp->vlanID ) - 1 );

    /*
     * Insert this configuration into link
     */
    if( gpvlan_Config_Head == NULL )
    {
        gpvlan_Config_Head  = pvlan_Config_Temp;
    }
    else
    {
        vlan_vlanidconfiguration_t *pvlan_Config_curr = NULL;
        pvlan_Config_curr = gpvlan_Config_Head;

        while( pvlan_Config_curr->nextlink != NULL )
        {
            pvlan_Config_curr = pvlan_Config_curr->nextlink;
        }

        pvlan_Config_curr->nextlink = pvlan_Config_Temp;
    }
    return RETURN_OK;
}

//This HAL utility is used delete the VLAN ID, Group Name configuration from link
int delete_VLAN_ConfigEntry(char *groupName)
{
    vlan_vlanidconfiguration_t *pvlan_Config_prev = NULL;
    vlan_vlanidconfiguration_t *pvlan_Config_curr = NULL;

    if( groupName == NULL )
    {
        bcmuLog_error("groupName is NULL!");
        return RETURN_ERR;
    }

    /* Assign the Head Configuration into pre and curr Configuration */
    pvlan_Config_prev = NULL;
    pvlan_Config_curr = gpvlan_Config_Head;

    /* Traverse the link while getting corresponding link */
    while( pvlan_Config_curr != NULL )
    {
        if( strcmp( pvlan_Config_curr->groupName, groupName ) == 0 )
        {
            if( pvlan_Config_prev == NULL )
                gpvlan_Config_Head = pvlan_Config_curr->nextlink;
            else
                pvlan_Config_prev->nextlink = pvlan_Config_curr->nextlink;

            free( pvlan_Config_curr );
            pvlan_Config_curr = NULL;
            bcmuLog_debug(" find the vlan entry %s\n", groupName);

            break;
        }

        pvlan_Config_prev = pvlan_Config_curr;
        pvlan_Config_curr = pvlan_Config_curr->nextlink;
    }

    return RETURN_OK;
}

// <:copyright-BRCM:2013:DUAL/GPL:standard
// 
//    Copyright (c) 2013 Broadcom 
//    All Rights Reserved
// 
// Unless you and Broadcom execute a separate written software license
// agreement governing use of this software, this software is licensed
// to you under the terms of the GNU General Public License version 2
// (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
// with the following added to such license:
// 
//    As a special exception, the copyright holders of this software give
//    you permission to link this software with independent modules, and
//    to copy and distribute the resulting executable under terms of your
//    choice, provided that you also meet, for each linked independent
//    module, the terms and conditions of the license of that module.
//    An independent module is a module which is not derived from this
//    software.  The special exception does not apply to any modifications
//    of the software.
// 
// Not withstanding the above, under no circumstances may you combine
// this software in any way with any other Broadcom software provided
// under a license other than the GPL, without Broadcom's express prior
// written consent.
// 
// :>
/*
 * pbit_to_dscp object user header file.
 * This header file is generated automatically. Do not edit!
 */
#ifndef _RDPA_AG_PBIT_TO_DSCP_USR_H_
#define _RDPA_AG_PBIT_TO_DSCP_USR_H_

#include <sys/ioctl.h>
#include "rdpa_user.h"
#include "rdpa_user_types.h"
#include "rdpa_pbit_to_dscp_user_ioctl_ag.h"

/** \addtogroup pbit_to_dscp
 * @{
 */


/** Get pbit_to_dscp type handle.
 *
 * This handle should be passed to bdmf_new_and_set() function in
 * order to create a pbit_to_dscp object.
 * \return pbit_to_dscp type handle
 */
static inline bdmf_type_handle rdpa_pbit_to_dscp_drv(void)
{
	rdpa_ioctl_cmd_t pa = {0};
	int fd, ret = 0;

	pa.cmd = RDPA_PBIT_TO_DSCP_DRV;
	fd = open(RDPA_USR_DEV_NAME, O_RDWR);
	if (fd < 0)
	{
		rdpa_usr_error("%s: %s\n", RDPA_USR_DEV_NAME, strerror(errno));
		return 0;
	}

	ret = ioctl(fd, RDPA_PBIT_TO_DSCP_IOCTL, &pa);
	if (ret)
	{
		rdpa_usr_error("ioctl failed, Errno[%s] ret=%d\n", strerror(errno), ret);
		close(fd);
		return 0;
	}

	close(fd);
	return pa.drv;
}

/** Get pbit_to_dscp object.

 * This function returns pbit_to_dscp object instance.
 * \param[out] pbit_to_dscp_obj    Object handle
 * \return    0=OK or error <0
 */
static inline int rdpa_pbit_to_dscp_get(bdmf_object_handle *pbit_to_dscp_obj)
{
	rdpa_ioctl_cmd_t pa = {0};
	int fd, ret = 0;

	pa.cmd = RDPA_PBIT_TO_DSCP_GET;
	fd = open(RDPA_USR_DEV_NAME, O_RDWR);
	if (fd < 0)
	{
		rdpa_usr_error("%s: %s\n", RDPA_USR_DEV_NAME, strerror(errno));
		return -EINVAL;
	}
	ret = ioctl(fd, RDPA_PBIT_TO_DSCP_IOCTL, &pa);
	if (ret)
	{
		rdpa_usr_error("ioctl failed, Errno[%s] ret=%d\n", strerror(errno), ret);
		close(fd);
		return ret;
	}

	*pbit_to_dscp_obj = pa.mo;
	close(fd);
	return pa.ret;
}

/** Get pbit_to_dscp/pbit_map attribute entry.
 *
 * Get PBIT DSCP array.
 * \param[in]   mo_ pbit_to_dscp object handle or mattr transaction handle
 * \param[in]   ai_ Attribute array index
 * \param[out]  pbit_map_ Attribute value
 * \return 0 or error code < 0
 * The function can be called in task context only.
 */
static inline int rdpa_pbit_to_dscp_pbit_map_get(bdmf_object_handle mo_, bdmf_index ai_, rdpa_dscp *pbit_map_)
{
	rdpa_ioctl_cmd_t pa = {0};
	int fd, ret;

	pa.mo = mo_;
	pa.ai = (bdmf_index)(long)ai_;
	pa.ptr = (bdmf_ptr)(unsigned long)pbit_map_;
	pa.cmd = RDPA_PBIT_TO_DSCP_PBIT_MAP_GET;

	fd = open(RDPA_USR_DEV_NAME, O_RDWR);
	if (fd < 0)
	{
		rdpa_usr_error("%s: %s\n", RDPA_USR_DEV_NAME, strerror(errno));
		return -EINVAL;
	}
	ret = ioctl(fd, RDPA_PBIT_TO_DSCP_IOCTL, &pa);
	if (ret)
	{
		rdpa_usr_error("ioctl failed, ret=%d\n", ret);
		close(fd);
		return ret;
	}

	close(fd);
	return pa.ret;
}


/** Set pbit_to_dscp/pbit_map attribute entry.
 *
 * Set PBIT DSCP array.
 * \param[in]   mo_ pbit_to_dscp object handle or mattr transaction handle
 * \param[in]   ai_ Attribute array index
 * \param[in]   pbit_map_ Attribute value
 * \return 0 or error code < 0
 * The function can be called in task context only.
 */
static inline int rdpa_pbit_to_dscp_pbit_map_set(bdmf_object_handle mo_, bdmf_index ai_, rdpa_dscp pbit_map_)
{
	rdpa_ioctl_cmd_t pa = {0};
	int fd, ret;

	pa.mo = mo_;
	pa.ai = (bdmf_index)(long)ai_;
	pa.parm = (uint64_t)(long)pbit_map_;
	pa.cmd = RDPA_PBIT_TO_DSCP_PBIT_MAP_SET;

	fd = open(RDPA_USR_DEV_NAME, O_RDWR);
	if (fd < 0)
	{
		rdpa_usr_error("%s: %s\n", RDPA_USR_DEV_NAME, strerror(errno));
		return -EINVAL;
	}
	ret = ioctl(fd, RDPA_PBIT_TO_DSCP_IOCTL, &pa);
	if (ret)
	{
		rdpa_usr_error("ioctl failed, ret=%d\n", ret);
		close(fd);
		return ret;
	}

	close(fd);
	return pa.ret;
}


/** Get pbit_to_dscp/pbit_map_non_ip attribute.
 *
 * Get none IP mapping.
 * \param[in]   mo_ pbit_to_dscp object handle or mattr transaction handle
 * \param[out]  pbit_map_non_ip_ Attribute value
 * \return 0 or error code < 0
 * The function can be called in task context only.
 */
static inline int rdpa_pbit_to_dscp_pbit_map_non_ip_get(bdmf_object_handle mo_, bdmf_number *pbit_map_non_ip_)
{
	rdpa_ioctl_cmd_t pa = {0};
	int fd, ret;

	pa.mo = mo_;
	pa.ptr = (bdmf_ptr)(unsigned long)pbit_map_non_ip_;
	pa.cmd = RDPA_PBIT_TO_DSCP_PBIT_MAP_NON_IP_GET;

	fd = open(RDPA_USR_DEV_NAME, O_RDWR);
	if (fd < 0)
	{
		rdpa_usr_error("%s: %s\n", RDPA_USR_DEV_NAME, strerror(errno));
		return -EINVAL;
	}
	ret = ioctl(fd, RDPA_PBIT_TO_DSCP_IOCTL, &pa);
	if (ret)
	{
		rdpa_usr_error("ioctl failed, ret=%d\n", ret);
		close(fd);
		return ret;
	}

	close(fd);
	return pa.ret;
}


/** Set pbit_to_dscp/pbit_map_non_ip attribute.
 *
 * Set none IP mapping.
 * \param[in]   mo_ pbit_to_dscp object handle or mattr transaction handle
 * \param[in]   pbit_map_non_ip_ Attribute value
 * \return 0 or error code < 0
 * The function can be called in task context only.
 */
static inline int rdpa_pbit_to_dscp_pbit_map_non_ip_set(bdmf_object_handle mo_, bdmf_number pbit_map_non_ip_)
{
	rdpa_ioctl_cmd_t pa = {0};
	int fd, ret;

	pa.mo = mo_;
	pa.parm = (uint64_t)(long)pbit_map_non_ip_;
	pa.cmd = RDPA_PBIT_TO_DSCP_PBIT_MAP_NON_IP_SET;

	fd = open(RDPA_USR_DEV_NAME, O_RDWR);
	if (fd < 0)
	{
		rdpa_usr_error("%s: %s\n", RDPA_USR_DEV_NAME, strerror(errno));
		return -EINVAL;
	}
	ret = ioctl(fd, RDPA_PBIT_TO_DSCP_IOCTL, &pa);
	if (ret)
	{
		rdpa_usr_error("ioctl failed, ret=%d\n", ret);
		close(fd);
		return ret;
	}

	close(fd);
	return pa.ret;
}

/** @} end of pbit_to_dscp Doxygen group */




#endif /* _RDPA_AG_PBIT_TO_DSCP_USR_H_ */

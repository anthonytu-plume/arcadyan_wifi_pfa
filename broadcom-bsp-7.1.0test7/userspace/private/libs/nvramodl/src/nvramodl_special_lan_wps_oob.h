#ifndef __NVRAMODL_SPECIAL_LAN_WPS_OOB_H__
#define __NVRAMODL_SPECIAL_LAN_WPS_OOB_H__

#include <nvxlate/nvxlate_ret.h>
#include <nvxlate/nvxlate_types.h>

NvxlateRet nvramodl_special_lan_wps_oob_get(const char *nvname, char *value, size_t size);
NvxlateRet nvramodl_special_lan_wps_oob_set(const char *nvname, const char *value);
NvxlateRet nvramodl_special_lan_wps_oob_foreach(nvxlate_foreach_func cb, void *data);

#endif /* __NVRAMODL_SPECIAL_LAN_WPS_OOB_H__ */

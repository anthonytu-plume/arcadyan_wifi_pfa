/*
 * Broadcom SDK
 * Copyright (c) 2026 Broadcom Limited
 * Broadcom Proprietary and Confidential. All rights reserved
 */

/** @file
 * Select IP files to include for API
 */

#ifndef MERLIN16_API_SELECT_DEFNS_H
#define MERLIN16_API_SELECT_DEFNS_H

#include "merlin16_ipconfig.h"
#include "merlin16_field_access.h"

#   include "merlin16_api_uc_common.h"

/****************************************************************************
 * @name Register Access Macro Inclusions
 *
 * All cores provide access to hardware control/status registers.
 ****************************************************************************/
/**@{*/

/**
 * This build includes register access macros for the MERLIN16 core.
 */
#include "merlin16_fields.h"

/**@}*/


/****************************************************************************
 * @name RAM Access Macro Inclusions
 *
 * Some cores also provide access to firmware control/status RAM variables.
 ****************************************************************************/
/**@{*/

/**
 * This build includes macros to access Merlin16 microcode RAM variables.
 */
#include "merlin16_api_uc_vars_rdwr_defns.h"
/**@}*/

#endif

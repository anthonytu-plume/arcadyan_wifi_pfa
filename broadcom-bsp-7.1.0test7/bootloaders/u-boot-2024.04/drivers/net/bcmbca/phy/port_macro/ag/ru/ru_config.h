// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright (c) 2026 Broadcom Limited
 * All Rights Reserved
 */

#ifndef _RU_CONIFIG_H_
#define _RU_CONIFIG_H_

/* Register access bypasses function interface and error checking instead
 * generating register accesses as inline memory dereference.
 */
#ifndef RU_FUNCTION_REG_ACCESS
#define RU_FUNCTION_REG_ACCESS 0
#endif

/* Include title and description strings from RDB.  Note, this will take up a
   very large amount of RAM on bigger systems. */
#ifndef RU_INCLUDE_DESC
#define RU_INCLUDE_DESC 0
#endif

/* Include field defitions in the register database */
#ifndef RU_INCLUDE_FIELD_DB
#define RU_INCLUDE_FIELD_DB 0
#endif

/* Include read/write access field in database */
#ifndef RU_INCLUDE_ACCESS
#define RU_INCLUDE_ACCESS 0
#endif

#endif /* End of file ru_config.h */

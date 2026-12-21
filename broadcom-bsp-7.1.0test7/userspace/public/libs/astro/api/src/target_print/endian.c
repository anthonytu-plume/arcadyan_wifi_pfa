/***********************************************************************
 *
 * Copyright (c) 2026 Broadcom
 * All Rights Reserved
 *
 * <:copyright-BRCM:2026:DUAL/GPL:standard
 * 
 *    Copyright (c) 2026 Broadcom
 *    All Rights Reserved
 * 
 * Unless you and Broadcom execute a separate written software license
 * agreement governing use of this software, this software is licensed
 * to you under the terms of the GNU General Public License version 2
 * (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
 * with the following added to such license:
 * 
 *    As a special exception, the copyright holders of this software give
 *    you permission to link this software with independent modules, and
 *    to copy and distribute the resulting executable under terms of your
 *    choice, provided that you also meet, for each linked independent
 *    module, the terms and conditions of the license of that module.
 *    An independent module is a module which is not derived from this
 *    software.  The special exception does not apply to any modifications
 *    of the software.
 * 
 * Not withstanding the above, under no circumstances may you combine
 * this software in any way with any other Broadcom software provided
 * under a license other than the GPL, without Broadcom's express prior
 * written consent.
 * 
 * :>
 *
 ************************************************************************/

#include "endian.h"

#ifdef BCM_BIG_ENDIAN
/* Big endian platform */

/* This function works on an array of byte, according to a layout information
 * which delimits the different fields (short, int, long) to be processed */
int bigEndianByteSwap(uint8_t *data, typeLayout *layout)
{
  uint8_t tmpBytes[8];            /* max 64 bits supported */
  int i = 0, j, k;

  while (layout[i].occurence != 0)
  {
    if (layout[i].size > 8) {
      //FATAL_ERROR("Does not support object sizes larger than 8 bytes");
      return -1;
    }
    else

    if (layout[i].size == 1)
      data+=layout[i].occurence;

    else
    {
      for (j=0; j<layout[i].occurence; j++)
      {
        for (k=0; k<layout[i].size; k++)
          tmpBytes[k] = data[k];

        for (k=0; k<layout[i].size; k++)
          data[k] = tmpBytes[layout[i].size-k-1];

        data+=layout[i].size;
      }
    }
    i++;
  }
  return 0;
}

/* Byteswap functions for different word sizes. Use these via the macros
 * defined in header */

uint16_t bswap16(const uint16_t arg)
{
  return ((arg<<8) | (arg>>8));
}

uint32_t bswap32(const uint32_t arg)
{
  uint8_t res[4];

  res[0] = ((uint8_t *)(&arg))[3];
  res[1] = ((uint8_t *)(&arg))[2];
  res[2] = ((uint8_t *)(&arg))[1];
  res[3] = ((uint8_t *)(&arg))[0];

  return (*(uint32_t *)res);
}

uint64_t bswap64(const uint64_t arg)
{
  uint8_t res[8];

  res[0] = ((uint8_t *)(&arg))[7];
  res[1] = ((uint8_t *)(&arg))[6];
  res[2] = ((uint8_t *)(&arg))[5];
  res[3] = ((uint8_t *)(&arg))[4];
  res[4] = ((uint8_t *)(&arg))[3];
  res[5] = ((uint8_t *)(&arg))[2];
  res[6] = ((uint8_t *)(&arg))[1];
  res[7] = ((uint8_t *)(&arg))[0];

  return (*(uint64_t *)res);
}

#endif

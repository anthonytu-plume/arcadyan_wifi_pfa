/***********************************************************************
 *
<:copyright-BRCM:2011:DUAL/GPL:standard

   Copyright (c) 2011 Broadcom 
   All Rights Reserved

Unless you and Broadcom execute a separate written software license
agreement governing use of this software, this software is licensed
to you under the terms of the GNU General Public License version 2
(the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
with the following added to such license:

   As a special exception, the copyright holders of this software give
   you permission to link this software with independent modules, and
   to copy and distribute the resulting executable under terms of your
   choice, provided that you also meet, for each linked independent
   module, the terms and conditions of the license of that module.
   An independent module is a module which is not derived from this
   software.  The special exception does not apply to any modifications
   of the software.

Not withstanding the above, under no circumstances may you combine
this software in any way with any other Broadcom software provided
under a license other than the GPL, without Broadcom's express prior
written consent.

:>
 *
 ************************************************************************/

#include <fcntl.h>
#include <stdlib.h>
#include <string.h>

#include "cms.h"
#include "cms_util.h"

static char _randstrbuf[MAX_RANDSTRING_LEN+1];
static char *randspace="abcdefghijklmnopqurstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";

static int getRandomBytes(unsigned char* bytes, int len)
{
    int dev_random_fd;

    dev_random_fd = open("/dev/urandom", O_RDONLY|O_NONBLOCK);
    if (dev_random_fd < 0)
    {
        printf("Could not open /dev/urandom\n");
        return -1;
    }

    if(read(dev_random_fd, bytes, len) < 0)
    {
        printf("Could not read /dev/urandom\n");
        close(dev_random_fd);
        return -1;
    }
    close(dev_random_fd);
    return 0;
}

char *cmsRand_getRandString(UINT32 minchars, UINT32 maxchars)
{
   UINT32 i;
   int mod;
   unsigned long randNum[MAX_RANDSTRING_LEN] = {0};

   if (maxchars > MAX_RANDSTRING_LEN)
      return NULL;

   if (maxchars < minchars)
      return NULL;

   if (minchars < 1)
      return NULL;

   if(getRandomBytes((unsigned char*)&randNum, sizeof(unsigned long) * maxchars)) 
      return NULL;

   memset(_randstrbuf, 0, sizeof(_randstrbuf));
   for (i=0; i < maxchars; i++)
   {
      // first char is a-z, rest of chars can be anything
      mod = (0==i) ? 26 : strlen(randspace);
      _randstrbuf[i] = randspace[randNum[i] % mod];

      if (i+1 >= minchars)
      {         
         _randstrbuf[i] = randspace[randNum[i] % mod];

         // we've satisfied the minchars requirement, see if we break
         if (0 == (randNum[i] % 2))
            break;
      }
   }

   return _randstrbuf;
}


static UINT32 getBackupRandomNumber(void)
{
   CmsTimestamp tms = {0,0};
   cmsTms_get(&tms);
   return (tms.nsec);
}

UINT32 cmsRand_getRandomNumber(void)
{
   int fd = -1;
   ssize_t n;
   UINT32 r = 0;

   fd = open("/dev/urandom", O_RDONLY|O_NONBLOCK);
   if (fd < 0)
   {
      // Could not even open /dev/urandom
      cmsLog_error("could not open /dev/urandom, get backup random number instead");
      return (getBackupRandomNumber());
   }

   n = read(fd, &r, sizeof(r));
   close(fd);
   if (n != 4)
   {
      // The only reason this will fail is if there is not enough randomness
      // in the system, which could happen very early during startup.
      cmsLog_error("could not read from /dev/urandom, expected 4 got %zd, use backup random number instead", n);
      r = getBackupRandomNumber();
   }

   return r;
}

UINT32 cmsRand_getRandomNumberInRange(UINT32 min, UINT32 max)
{
   UINT32 r, range;

   if (max <= min)
   {
      cmsLog_error("invalid range %u - %u", min, max);
      return min;
   }

   r = cmsRand_getRandomNumber();

   // restrict random number to the specified range
   range = (r % (max - min)) + min;

   // one last sanity check
   if ((range >= min) && (range < max))
   {
      /* coverity[return_overflow] the algorithm is correct */
      return range;  // this is the expected path
   }
   else
   {
      return min;  // not in expected range, so just return min
   }
}

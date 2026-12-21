/***********************************************************************
 * <:copyright-BRCM:2018:DUAL/GPL:standard
 * 
 *    Copyright (c) 2018 Broadcom 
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
 ************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>



#include <string.h>

#define MIN(a,b) (((a) < (b)) ? (a) : (b))

int rline(char *b, int max)
{
  int i;
  int n;
  i = 0;
  do {
    n = read(STDIN_FILENO, b+i, 1);
    i++;
  } while ((n > 0) && (b[i-1] != '\n') && (b[i-1] != '\0') && (i < max-1));

  /* 1. Fix EOF/read failure scenario: if the last read got no data, unconditionally revert the empty i++ */
  if (n <= 0) {
      i--;
  }

  /* 2. Check if the last successfully read character is a newline */
  /* Note: If it is '\0', it is considered valid content. Go to the else branch to append a null terminator. */
  if (i > 0 && b[i-1] == '\n') {
      b[i-1] = 0;  /* Replace '\n' with '\0' (strip newline) */
      return i-1;  /* Return actual character length (excluding '\n') */
  } else {
      b[i] = 0;    /* Safely null-terminate at current position for boundary, EOF, or '\0' */
      return i;    /* Return actual number of bytes written to buffer */
  }
}

int main ()
{
  char buf[128];
  int i;
  /* long int off; Unused variable */
  int len;
  int new;
  char fname[128];
  char flen[128];
  /* off = 0; Unused variable initialization */
  i = 0;

  while (1)
    {
      if (rline(fname, sizeof(fname)) == 0) {
        return(0);
      }
      printf ("filename %s\n", fname);
      
      /* Defend against absolute paths, subdirectories, and directory traversal */
      if (strchr(fname, '/') != NULL || strstr(fname, "..") != NULL) {
        printf ("rejecting unsafe path %s\n", fname);
        return(1);
      }

      rline(flen, sizeof(flen));
      len = (int) strtoul (flen, NULL, 10);
      printf ("size %s parsed to %d\n", flen, len);
      new = creat(fname, 0777);
      i = 0;
      while (0 != (i = read (STDIN_FILENO, buf, MIN (128, len))))
	{
	  len = len - i;
	  printf ("%d bytes %d remain\n", i, len);
          write(new, buf, i);
	}
      close(new);
      i = 0;
    }
}


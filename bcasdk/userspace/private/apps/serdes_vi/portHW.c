/*
  <:copyright-BRCM:2021:proprietary:standard
  
     Copyright (c) 2021 Broadcom 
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
*/

/* #define TRACE_PRINT 1 */

#include <unistd.h>
#include <ctype.h>
#include <time.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <fcntl.h>
#include <string.h>
#include <sys/ioctl.h>
#include "board.h"
#include "configVM.h"
#include "configVM_parse.tab.h"
#include "configVM_parse.yy.h"
#include "robinhoodhash.h"
#include "portHW.h"

#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
/* MDIO /proc interface path */
#define PROC_MDIO_PATH "/proc/serdes_wan/mdio"

/* MDIO address range */
#define MDIO_ADDR_RANGE_START  0x801B4400
#define MDIO_ADDR_RANGE_END    0x801CFFFF

/* MDIO operation error state */
static int g_port_mdio_last_error = 0;

/* Error codes */
#define MDIO_SUCCESS           0
#define MDIO_ERR_FILE_OPEN    -1
#define MDIO_ERR_FILE_WRITE   -2
#define MDIO_ERR_FILE_READ    -3
#define MDIO_ERR_PARSE        -4
#define MDIO_ERR_PHY_FAIL     -5
#endif /* CONFIG_BCM968375 || CONFIG_BCM968565 */

/* bool tracePortHW = true; */

/**
 * Direct memory read via /dev/brcmboard ioctl
 * 
 * This function provides direct hardware register access using the
 * board device driver ioctl interface. It bypasses any MDIO routing.
 * 
 * @param vm      - Machine state
 * @param address - Physical memory address to read
 * @return        - 32-bit value read from address, or -1 on error
 */
uint32_t port_direct_mem_read32(machineState *vm, uint32_t address)
{
  BOARD_MEMACCESS_IOCTL_PARMS parms;
  int fd;
  char buf[16];
  uint32_t value;
  
  if ((fd = open (BOARD_DEVICE_NAME, O_RDWR)) < 0)
  {
    printf ("Can't open /dev/brcmboard ");
    return -1; /* TBD exit - for this critical error ??? */
  }

  parms.address = address;
  parms.size = 4;
  parms.space = BOARD_MEMACCESS_IOCTL_SPACE_REG; /* BOARD_MEMACCESS_IOCTL_SPACE_KERN; */
  parms.count = 1;
  parms.buf = buf;
  parms.op = BOARD_MEMACCESS_IOCTL_OP_READ;
  ioctl(fd, BOARD_IOCTL_MEM_ACCESS, &parms);
  value = *(uint32_t *)buf;
  close(fd);
  
  return value;
}

/**
 * Direct memory write via /dev/brcmboard ioctl
 * 
 * This function provides direct hardware register access using the
 * board device driver ioctl interface. It bypasses any MDIO routing.
 * 
 * @param vm      - Machine state
 * @param address - Physical memory address to write
 * @param data    - 32-bit value to write to address
 */
void port_direct_mem_write32(machineState *vm, uint32_t address, uint32_t data)
{
  BOARD_MEMACCESS_IOCTL_PARMS parms;
  int fd;
  char buf[16];
  
  if ((fd = open (BOARD_DEVICE_NAME, O_RDWR)) < 0)
  {
    printf ("Can't open /dev/brcmboard ");
    return; /* TBD exit - for this critical error ??? */
  }

  parms.address = address;
  parms.size = 4;
  parms.space = BOARD_MEMACCESS_IOCTL_SPACE_REG; /* BOARD_MEMACCESS_IOCTL_SPACE_KERN */
  parms.count = 1;
  *(unsigned long *)buf = data;
  parms.buf = buf;
  parms.op = BOARD_MEMACCESS_IOCTL_OP_WRITE;
  ioctl(fd, BOARD_IOCTL_MEM_ACCESS, &parms);
  close(fd);
}

#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
/**
 * Get last MDIO operation error code
 * 
 * Returns: 0 on success, negative error code on failure
 */
int port_mdio_get_last_error(void)
{
    return g_port_mdio_last_error;
}

/**
 * Check if address is in MDIO register range
 * 
 * MDIO range: 0x801B4400 - 0x801CFFFF
 * 
 * @param address - 32-bit address to check
 * @return        - 1 if address is in MDIO range, 0 otherwise
 */
static inline int is_mdio_address(uint32_t address)
{
    return ((address >= MDIO_ADDR_RANGE_START) && (address <= MDIO_ADDR_RANGE_END));
}

/**
 * Read MDIO Clause 45 register via /proc/serdes_wan/mdio
 * 
 * This function uses the Method 1 interface where:
 * 1. Write operation triggers MDIO read and stores result in kernel
 * 2. Read operation retrieves stored result via copy_to_user()
 * 
 * @param vm          - Machine state (for API consistency)
 * @param encoded_addr - 32-bit encoded address
 *                      Format: Hardware memory-mapped address
 *                      Examples:
 *                        0x801C4000 → Device 1, Register 0xD000
 *                        0x801B4400 → Device 3, Register 0x9100
 * @return           - 16-bit register value on success
 *                     0xFFFF on error (check port_mdio_get_last_error())
 */
uint16_t port_mdio_read16(machineState *vm, uint32_t encoded_addr)
{
    int fd;
    FILE *fp;
    char write_buf[64];
    char read_buf[256];
    ssize_t bytes_written;
    uint32_t dev, reg;
    uint16_t value = 0xFFFF;
    int ret;
    
    /* Reset error state */
    g_port_mdio_last_error = MDIO_SUCCESS;
    
    /* Step 1: Write encoded address to trigger MDIO read operation */
    fd = open(PROC_MDIO_PATH, O_WRONLY);
    if (fd < 0)
    {
        printf("port_mdio_read16: Failed to open %s for write: %s\n", 
               PROC_MDIO_PATH, strerror(errno));
        g_port_mdio_last_error = MDIO_ERR_FILE_OPEN;
        return 0xFFFF;
    }
    
    /* Format write command */
    snprintf(write_buf, sizeof(write_buf), "0x%08x", encoded_addr);
    bytes_written = write(fd, write_buf, strlen(write_buf));
    close(fd);
    
    if (bytes_written < 0)
    {
        printf("port_mdio_read16: Failed to write address 0x%08x: %s\n", 
               encoded_addr, strerror(errno));
        g_port_mdio_last_error = MDIO_ERR_FILE_WRITE;
        return 0xFFFF;
    }
    
    /* 
     * Step 2: Read stored result from /proc/serdes_wan/mdio
     * 
     * Kernel has now performed the MDIO operation and stored the result
     * in g_mdio_last_result. Reading will retrieve it via copy_to_user().
     */
    fp = fopen(PROC_MDIO_PATH, "r");
    if (!fp)
    {
        printf("port_mdio_read16: Failed to open %s for read: %s\n", 
               PROC_MDIO_PATH, strerror(errno));
        g_port_mdio_last_error = MDIO_ERR_FILE_READ;
        return 0xFFFF;
    }
    
    /* Read result line using fgets() */
    if (fgets(read_buf, sizeof(read_buf), fp) == NULL)
    {
        printf("port_mdio_read16: Failed to read result\n");
        fclose(fp);
        g_port_mdio_last_error = MDIO_ERR_FILE_READ;
        return 0xFFFF;
    }
    fclose(fp);
    
    /* Step 3: Parse result string */
    if (strstr(read_buf, "MDIO_READ_OK") != NULL)
    {
        /* Parse: "MDIO_READ_OK dev=1 reg=0xd000 val=0x1234" */
        if (sscanf(read_buf, "MDIO_READ_OK dev=%u reg=0x%x val=0x%hx", 
                   &dev, &reg, &value) == 3)
        {
            g_port_mdio_last_error = MDIO_SUCCESS;
            return value;
        }
        else
        {
            printf("port_mdio_read16: Failed to parse success result: '%s'\n", 
                   read_buf);
            g_port_mdio_last_error = MDIO_ERR_PARSE;
            return 0xFFFF;
        }
    }
    else if (strstr(read_buf, "MDIO_READ_ERROR") != NULL)
    {
        /* Parse: "MDIO_READ_ERROR dev=1 reg=0xd000 ret=-5" */
        if (sscanf(read_buf, "MDIO_READ_ERROR dev=%u reg=0x%x ret=%d", 
                   &dev, &reg, &ret) == 3)
        {
            printf("port_mdio_read16: MDIO operation failed - "
                   "dev=%u reg=0x%04x ret=%d\n", dev, reg, ret);
            g_port_mdio_last_error = MDIO_ERR_PHY_FAIL;
            return 0xFFFF;
        }
        else
        {
            printf("port_mdio_read16: Failed to parse error result: '%s'\n", 
                   read_buf);
            g_port_mdio_last_error = MDIO_ERR_PARSE;
            return 0xFFFF;
        }
    }
    else
    {
        /* Unexpected response (might be usage message if no operation yet) */
        printf("port_mdio_read16: Unexpected response: '%s'\n", read_buf);
        g_port_mdio_last_error = MDIO_ERR_PARSE;
        return 0xFFFF;
    }
}

/**
 * Write MDIO Clause 45 register via /proc/serdes_wan/mdio
 * 
 * This function uses the Method 1 interface where:
 * 1. Write operation triggers MDIO write and stores confirmation in kernel
 * 2. Read operation retrieves stored confirmation via copy_to_user()
 * 
 * @param vm          - Machine state (for API consistency)
 * @param encoded_addr - 32-bit encoded address
 * @param value       - 16-bit value to write
 */
void port_mdio_write16(machineState *vm, uint32_t encoded_addr, uint16_t value)
{
    int fd;
    FILE *fp;
    char write_buf[64];
    char read_buf[256];
    ssize_t bytes_written;
    uint32_t dev, reg;
    uint16_t val;
    int ret;
    
    /* Reset error state */
    g_port_mdio_last_error = MDIO_SUCCESS;
    
    /* Step 1: Write address and value to trigger MDIO write operation */
    fd = open(PROC_MDIO_PATH, O_WRONLY);
    if (fd < 0)
    {
        printf("port_mdio_write16: Failed to open %s for write: %s\n", 
               PROC_MDIO_PATH, strerror(errno));
        g_port_mdio_last_error = MDIO_ERR_FILE_OPEN;
        return;
    }
    
    /* Format write command: "0x<addr> 0x<val>" */
    snprintf(write_buf, sizeof(write_buf), "0x%08x 0x%04x", 
             encoded_addr, value);
    bytes_written = write(fd, write_buf, strlen(write_buf));
    close(fd);
    
    if (bytes_written < 0)
    {
        printf("port_mdio_write16: Failed to write command: %s\n", 
               strerror(errno));
        g_port_mdio_last_error = MDIO_ERR_FILE_WRITE;
        return;
    }
    
    /* 
     * Step 2: Read stored confirmation from /proc/serdes_wan/mdio
     * 
     * Kernel has now performed the MDIO write and stored confirmation
     * in g_mdio_last_result. Reading will retrieve it via copy_to_user().
     */
    fp = fopen(PROC_MDIO_PATH, "r");
    if (!fp)
    {
        /* Write was sent but can't verify - assume success */
        printf("port_mdio_write16: Warning - write sent but cannot verify\n");
        return;
    }
    
    /* Read confirmation line using fgets() */
    if (fgets(read_buf, sizeof(read_buf), fp) == NULL)
    {
        /* Write was sent but can't verify - assume success */
        fclose(fp);
        return;
    }
    fclose(fp);
    
    /* Step 3: Parse confirmation string */
    if (strstr(read_buf, "MDIO_WRITE_OK") != NULL)
    {
        /* Parse: "MDIO_WRITE_OK dev=1 reg=0xd000 val=0x1234" */
        if (sscanf(read_buf, "MDIO_WRITE_OK dev=%u reg=0x%x val=0x%hx", 
                   &dev, &reg, &val) == 3)
        {
            g_port_mdio_last_error = MDIO_SUCCESS;
            /* Write successful - nothing more to do */
        }
        else
        {
            printf("port_mdio_write16: Failed to parse success result: '%s'\n", 
                   read_buf);
            g_port_mdio_last_error = MDIO_ERR_PARSE;
        }
    }
    else if (strstr(read_buf, "MDIO_WRITE_ERROR") != NULL)
    {
        /* Parse: "MDIO_WRITE_ERROR dev=1 reg=0xd000 val=0x1234 ret=-5" */
        if (sscanf(read_buf, "MDIO_WRITE_ERROR dev=%u reg=0x%x val=0x%hx ret=%d", 
                   &dev, &reg, &val, &ret) == 4)
        {
            printf("port_mdio_write16: MDIO operation failed - "
                   "dev=%u reg=0x%04x val=0x%04x ret=%d\n", 
                   dev, reg, val, ret);
            g_port_mdio_last_error = MDIO_ERR_PHY_FAIL;
        }
        else
        {
            printf("port_mdio_write16: Failed to parse error result: '%s'\n", 
                   read_buf);
            g_port_mdio_last_error = MDIO_ERR_PARSE;
        }
    }
    else
    {
        /* Unexpected response */
        printf("port_mdio_write16: Unexpected response: '%s'\n", read_buf);
        g_port_mdio_last_error = MDIO_ERR_PARSE;
    }
}
#endif /* CONFIG_BCM968375 || CONFIG_BCM968565 */

/**
 * Memory read with automatic MDIO routing
 * 
 * This function automatically routes register accesses based on address:
 * - MDIO range (0x801B4400 - 0x801CFF7D): Uses port_mdio_read16()
 * - All other addresses: Uses port_direct_mem_read32()
 * 
 * @param vm      - Machine state
 * @param address - Physical memory address to read
 * @return        - 32-bit value read from address, or -1/-1 on error
 * 
 * Note: MDIO registers are 16-bit, returned value is zero-extended to 32-bit
 */
uint32_t port_mem_read32(machineState *vm, uint32_t address)
{
#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
  /* Check if address is in MDIO range */
  if (is_mdio_address(address))
  {
    uint16_t mdio_value;
    
    /* Route through MDIO interface */
    mdio_value = port_mdio_read16(vm, address);
    
    /* Check for MDIO errors */
    if (port_mdio_get_last_error() != 0)
    {
      printf("port_mem_read32: MDIO read failed for address 0x%08x (error %d)\n",
             address, port_mdio_get_last_error());
      return 0xFFFFFFFF;  /* Return -1 to match original error behavior */
    }
    
    /* MDIO registers are 16-bit, extend to 32-bit */
    /* Upper 16 bits are zero, lower 16 bits contain register value */
    return (uint32_t)mdio_value;
  }
#endif /* CONFIG_BCM968375 || CONFIG_BCM968565 */
  
  /* For non-MDIO addresses, use direct ioctl access */
  return port_direct_mem_read32(vm, address);
}

/**
 * Memory write with automatic MDIO routing
 * 
 * This function automatically routes register accesses based on address:
 * - MDIO range (0x801B4400 - 0x801CFF7D): Uses port_mdio_write16()
 * - All other addresses: Uses port_direct_mem_write32()
 * 
 * @param vm      - Machine state
 * @param address - Physical memory address to write
 * @param data    - 32-bit value to write
 * 
 * Note: For MDIO registers (16-bit), only lower 16 bits of data are used
 */
void port_mem_write32(machineState *vm, uint32_t address, uint32_t data)
{
#if defined(CONFIG_BCM968375) || defined(CONFIG_BCM968565) || defined(CONFIG_BCM968565B0)
  /* Check if address is in MDIO range */
  if (is_mdio_address(address))
  {
    /* MDIO registers are 16-bit, use lower 16 bits of data */
    uint16_t mdio_value = (uint16_t)(data & 0xFFFF);
    
    /* Route through MDIO interface */
    port_mdio_write16(vm, address, mdio_value);
    
    /* Check for MDIO errors */
    if (port_mdio_get_last_error() != 0)
    {
      printf("port_mem_write32: MDIO write failed for address 0x%08x (error %d)\n",
             address, port_mdio_get_last_error());
      /* Note: Original function returns void, so just log error */
    }
    
    return;
  }
#endif /* CONFIG_BCM968375 || CONFIG_BCM968565 */
  
  /* For non-MDIO addresses, use direct ioctl access */
  port_direct_mem_write32(vm, address, data);
}

void port_nanosleep(machineState *vm, uint32_t ns)
{
  struct timespec req;
  struct timespec remain;
  int ret = 0;

  /* if (tracePortHW) printf("sleep: %d ns\n",ns); */

  req.tv_sec = 0;
  req.tv_nsec = ns;

  do {
    ret = nanosleep(&req, &remain);
    req = remain;
    remain.tv_sec = 0;
    remain.tv_nsec = 0;
  } while (ret == -1 && errno == EINTR);

  return;
}

#define NS_IN_SEC 1000000000L

void port_markTimeStart(machineState * vm)
{
  /* Actually store the alarm time in machineState, so we only have to compare for greater-than,
     rather than add time with each check for timeout. */
  struct timespec *alarm;
  unsigned long tmpNS;
  
  if (vm->timeStarted == NULL) {
    alarm = (struct timespec *)malloc(sizeof(struct timespec));
  } else {
    alarm = (struct timespec *) (vm->timeStarted);
  }
  struct timespec time;
#if (__STDC_VERSION__ <= 201112L)
  clock_gettime(CLOCK_REALTIME, &time);
#else
  timespec_get(&time, TIME_UTC);
#endif
  tmpNS = time.tv_nsec  + vm->longOpTimeout;
  alarm->tv_nsec = tmpNS % NS_IN_SEC;
  alarm->tv_sec =  time.tv_sec + (tmpNS/NS_IN_SEC);

/* timeStarted is platform dependent, so it's a (void *) */
vm->timeStarted = (void *) alarm;

/* printf("Long op: %lu\n",vm->longOpTimeout);
   printf("Time: %lu:%lu\n", time.tv_sec, time.tv_nsec);
   printf("Alarm: %lu:%lu\n",alarm->tv_sec, alarm->tv_nsec); */

return;
}

int port_checkForTimeout(machineState * vm)
{
  /* If timeout, return(1) */
  struct timespec time;
#if (__STDC_VERSION__ <= 201112L)
  clock_gettime(CLOCK_REALTIME, &time);
#else
  timespec_get(&time, TIME_UTC);
#endif
  if ( ( time.tv_sec >  ((struct timespec *) (vm->timeStarted))->tv_sec ) ||
       ( ( time.tv_sec == ((struct timespec *) (vm->timeStarted))->tv_sec ) &&
         ( time.tv_nsec >= ((struct timespec *) (vm->timeStarted))->tv_nsec) ))
    {
      return(1);
    }
  return (0);
}


void yyerror(YYLTYPE * locp, machineState * vm, void *scanner,
	     char const *s)
{
  fprintf(stderr, "%d:%d: error: %s\n", locp->first_line,
	  locp->first_column, s);
  fprintf(stderr, "%s\n", vm->line);
  for (int j = 0; j < (locp->first_column - 1); j++) {
    fprintf(stderr, " ");
  }
  for (int j = 0; j <= (locp->last_column - locp->first_column); j++) {
    fprintf(stderr, "^");
  }
  fprintf(stderr, "\n");
}

void *yyalloc(size_t bytes, void *yyscanner)
{
  /* if (tracePortHW) fprintf(stderr, "malloc %d bytes\n", (int)bytes); */
  return malloc(bytes);
}

void *yyrealloc(void *ptr, size_t bytes, void *yyscanner)
{
  /* if (tracePortHW) fprintf(stderr, "realloc %d bytes @ 0x%p\n",(int)bytes, ptr); */
  return realloc(ptr, bytes);
}

void yyfree(void *ptr, void *yyscanner)
{
  /* if (tracePortHW) fprintf(stderr, "free bytes @ 0x%p\n",ptr); */
  return free(ptr);
}


#if ((__GNUC_MAJOR__ > 6)||(__GNUC__ > 6) )
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wformat-truncation"
#endif
void hexDumpBuf(unsigned char *buf, int size)
{
  int row;
  int col;
  int j;
  const int cols = 16;
  char line[255];
  char lnew[255];

  for (row = 0; row <= (size / cols); row++) {
    bzero(line, 255);
    line[0] = 0;
    snprintf(line, 255, "%.4x  ", row * cols);
    for (col = 0; col < cols; col++) {
      if (row * cols + col >= size)
	break;
      snprintf(lnew, 255, "%s %.2x", line, buf[(row * cols) + col]);
      strncpy(line, lnew, 255);
    }
    if (col < cols) {		/* line up the ascii decoded out for fractional line */
      for (j = 0; j < (cols - col); j++) {
	snprintf(lnew, 255, "%s   ", line);
	strncpy(line, lnew, 255);
      }
    }
    snprintf(lnew, 255, "%s   ", line);
    strncpy(line, lnew, 255);
    for (col = 0; col < cols; col++) {
      if (row * cols + col >= size)
	break;
      if (buf[(row * cols) + col] == ' '
	  || isgraph(buf[(row * cols) + col])) {
	snprintf(lnew, 255, "%s%c", line, buf[(row * cols) + col]);
	strncpy(line, lnew, 255);
      } else {
	snprintf(lnew, 255, "%s%c", line, '.');
	strncpy(line, lnew, 255);
      }
    }
    printf("%s\r\n", line);
  }
  printf("\r\n");
}

#if ((__GNUC_MAJOR__ > 6)||(__GNUC__ > 6))
#pragma GCC diagnostic pop
#endif

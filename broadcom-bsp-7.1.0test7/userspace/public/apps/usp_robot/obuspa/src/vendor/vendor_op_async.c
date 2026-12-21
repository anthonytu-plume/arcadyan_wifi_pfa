/***********************************************************************
 *
 *
<:copyright-BRCM:2025:proprietary:standard

   Copyright (c) 2025 Broadcom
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
/**
 * \file vendor_op_async.c
 *
 */
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <ctype.h>
#include <errno.h>
#include <string.h>
#include <unistd.h>

#include <sys/param.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <sys/sysinfo.h>
#include <sys/time.h>
#include <sys/stat.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <net/if.h>
#include <netinet/ip.h>
#include <netinet/ip_icmp.h>
#include <netdb.h>
#include <fcntl.h>
#include <stdint.h>
#include <inttypes.h>

#include "usp_err_codes.h"
#include "vendor_defs.h"
#include "vendor_api.h"
#include "usp_api.h"
#include "usp_log.h"
#include "data_model.h"
#include "msg_handler.h"
#include "os_utils.h"

#include "vendor_op.h"

/* Portions of the code in this file may have been refactored with the help of AI */

#define DEFDATALEN   (64 - 8)	/* default data length */
#define MAXIPLEN    	60
#define MAXICMPLEN   76
/* Compute INET checksum */
#define checksum inet_cksum

/* Block I/O Test constants */
#define BLOCKIO_BLOCK_SIZE              1024                 // 1KB for low memory
#define BLOCKIO_TEST_SIZE               (1024 * 1024)        // 1MB for low memory
#define BLOCKIO_DEFAULT_ITERATIONS      3

typedef struct {
    int s;
    int datalen;
    struct sockaddr_in whereto;
    unsigned short seq;
    unsigned short id;
    char outpack[256];
} pinger_t;

typedef struct
{
   int requestInstance;
   unsigned int numOfRepetitions;
   char ipAddr[64];
} pingInput;

typedef struct
{
   int requestInstance;
   unsigned int duration;
} doMathInput;

typedef struct
{
   int requestInstance;
   int iterations;
   char mode[16]; //"read", "write", or "both"
   char device_path[256];
} blockIOTestInput;

typedef enum
{
   pingStatusType_Complete,
   pingStatusType_Cannot_Resolve_Host_Name,
   pingStatusType_No_Route_To_Host,
   pingStatusType_Internal_Error,
   pingStatusType_Other_Error
} ping_status_type_t;

typedef enum {
    BLOCKIO_TEST_READ = 1,
    BLOCKIO_TEST_WRITE = 2,
    BLOCKIO_TEST_BOTH = 3
} blockio_test_mode_t;

typedef struct {
    double read_speed_mbps;
    double write_speed_mbps;
    double read_iops;
    double write_iops;
    double read_latency_us;
    double write_latency_us;
} blockio_test_results_t;

// Global buffer for blockio test to minimize memory usage
static void *g_blockio_test_buffer = NULL;
static size_t g_blockio_buffer_size = 0;

static int allocate_blockio_test_buffer(void) {
    if (g_blockio_test_buffer && g_blockio_buffer_size >= BLOCKIO_BLOCK_SIZE) {
        return 0; // Buffer already allocated and large enough
    }
    
    // Free existing buffer if too small
    if (g_blockio_test_buffer) {
        free(g_blockio_test_buffer);
        g_blockio_test_buffer = NULL;
        g_blockio_buffer_size = 0;
    }
    
    // Allocate new buffer aligned to 4KB boundary for O_DIRECT compatibility
    // O_DIRECT requires buffer alignment to match filesystem block size (usually 4KB)
    if (posix_memalign(&g_blockio_test_buffer, 4096, BLOCKIO_BLOCK_SIZE) != 0) {
        USP_LOG_Error("%s: posix_memalign failed: errno:%d", __FUNCTION__, errno);
        return -1;
    }
    
    g_blockio_buffer_size = BLOCKIO_BLOCK_SIZE;
    
    // Verify buffer is properly aligned
    if ((uintptr_t)g_blockio_test_buffer % 4096 != 0) {
        USP_LOG_Error("%s: Buffer not properly aligned for O_DIRECT", __FUNCTION__);
        free(g_blockio_test_buffer);
        g_blockio_test_buffer = NULL;
        g_blockio_buffer_size = 0;
        return -1;
    }
    
    return 0;
}

static void free_blockio_test_buffer(void) {
    if (g_blockio_test_buffer) {
        free(g_blockio_test_buffer);
        g_blockio_test_buffer = NULL;
        g_blockio_buffer_size = 0;
    }
}

static double get_time_diff_ms(struct timespec *start, struct timespec *end) {
    return (end->tv_sec - start->tv_sec) * 1000.0 + 
           (end->tv_nsec - start->tv_nsec) / 1000000.0;
}

static void fill_blockio_buffer(void *buffer, size_t size) {
    uint8_t *buf = (uint8_t *)buffer;
    
    // Always use random pattern in low-memory mode
    for (size_t i = 0; i < size; i++) {
        buf[i] = rand() & 0xFF;
    }
}

static int perform_blockio_write_test(int fd, blockio_test_results_t *results) {
    size_t num_blocks = BLOCKIO_TEST_SIZE / BLOCKIO_BLOCK_SIZE;
    struct timespec start, end;
    double total_time_ms = 0;
    int ret = 0;
    
    // Use global buffer to minimize memory usage
    if (allocate_blockio_test_buffer() != 0) {
        return -1;
    }
    
    fill_blockio_buffer(g_blockio_test_buffer, BLOCKIO_BLOCK_SIZE);
    
    USP_LOG_Info("  Writing %zu blocks of %zu bytes each...", num_blocks, (size_t)BLOCKIO_BLOCK_SIZE);
    
    // Seek to beginning
    if (lseek(fd, 0, SEEK_SET) == -1) {
        USP_LOG_Error("%s: lseek failed: errno:%d", __FUNCTION__, errno);
        return -1;
    }
    
    clock_gettime(CLOCK_MONOTONIC, &start);
    
    for (size_t i = 0; i < num_blocks; i++) {
        ssize_t written = write(fd, g_blockio_test_buffer, BLOCKIO_BLOCK_SIZE);
        if (written != (ssize_t)BLOCKIO_BLOCK_SIZE) {
            if (written == -1) {
                USP_LOG_Error("%s: write failed: errno:%d", __FUNCTION__, errno);
            } else {
                USP_LOG_Error("%s: Short write: %zd bytes instead of %zu", __FUNCTION__, written, (size_t)BLOCKIO_BLOCK_SIZE);
            }
            ret = -1;
            break;
        }
    }
    
    clock_gettime(CLOCK_MONOTONIC, &end);
    
    total_time_ms = get_time_diff_ms(&start, &end);
    
    if (ret == 0) {
        results->write_speed_mbps = (BLOCKIO_TEST_SIZE / (1024.0 * 1024.0)) / (total_time_ms / 1000.0);
        results->write_iops = num_blocks / (total_time_ms / 1000.0);
        results->write_latency_us = (total_time_ms * 1000.0) / num_blocks;
    }
    
    return ret;
}

static int perform_blockio_read_test(int fd, blockio_test_results_t *results) {
    size_t num_blocks = BLOCKIO_TEST_SIZE / BLOCKIO_BLOCK_SIZE;
    struct timespec start, end;
    double total_time_ms = 0;
    int ret = 0;
    
    // Use global buffer to minimize memory usage
    if (allocate_blockio_test_buffer() != 0) {
        return -1;
    }
    
    USP_LOG_Info("  Reading %zu blocks of %zu bytes each...", num_blocks, (size_t)BLOCKIO_BLOCK_SIZE);
    
    // Seek to beginning
    if (lseek(fd, 0, SEEK_SET) == -1) {
        USP_LOG_Error("%s: lseek failed: errno:%d", __FUNCTION__, errno);
        return -1;
    }
    
    clock_gettime(CLOCK_MONOTONIC, &start);
    
    for (size_t i = 0; i < num_blocks; i++) {
        ssize_t bytes_read = read(fd, g_blockio_test_buffer, BLOCKIO_BLOCK_SIZE);
        if (bytes_read != (ssize_t)BLOCKIO_BLOCK_SIZE) {
            if (bytes_read == -1) {
                USP_LOG_Error("%s: read failed: errno:%d", __FUNCTION__, errno);
                ret = -1;
                break;
            } else if (bytes_read == 0) {
                // EOF reached
                USP_LOG_Info("  EOF reached after %zu blocks", i);
                num_blocks = i;
                break;
            } else {
                USP_LOG_Info("  Short read: %zd bytes instead of %zu at block %zu", 
                           bytes_read, (size_t)BLOCKIO_BLOCK_SIZE, i);
            }
        }
    }
    
    clock_gettime(CLOCK_MONOTONIC, &end);
    
    total_time_ms = get_time_diff_ms(&start, &end);
    
    if (num_blocks > 0) {
        size_t actual_bytes = num_blocks * BLOCKIO_BLOCK_SIZE;
        results->read_speed_mbps = (actual_bytes / (1024.0 * 1024.0)) / (total_time_ms / 1000.0);
        results->read_iops = num_blocks / (total_time_ms / 1000.0);
        results->read_latency_us = (total_time_ms * 1000.0) / num_blocks;
    }
    
    return ret;
}

static int run_blockio_test_iteration(const char *device_path, blockio_test_mode_t mode, blockio_test_results_t *results) {
    int fd;
    int flags = O_RDWR;
    
    // Check if device exists - return error if it doesn't exist
    struct stat st;
    if (stat(device_path, &st) == -1) {
        if (errno == ENOENT) {
            USP_LOG_Error("%s: Device path does not exist: %s", __FUNCTION__, device_path);
            return -1;
        } else {
            USP_LOG_Error("%s: stat failed: errno:%d", __FUNCTION__, errno);
            return -1;
        }
    }
    
    // Use O_DIRECT to bypass kernel buffers and get real storage performance
    // Note: O_DIRECT requires aligned buffers and may not work on all filesystems
    flags |= O_DIRECT;
    
    fd = open(device_path, flags, 0644);
    if (fd == -1) {
        // If O_DIRECT fails, try without it but add O_SYNC for synchronous I/O
        USP_LOG_Info("%s: O_DIRECT failed, trying O_SYNC instead", __FUNCTION__);
        flags = O_RDWR | O_SYNC;
        fd = open(device_path, flags, 0644);
        if (fd == -1) {
            USP_LOG_Error("%s: open failed: errno:%d", __FUNCTION__, errno);
            return -1;
        }
    }
    
    // For regular files, ensure they're large enough
    if (S_ISREG(st.st_mode)) {
        if (ftruncate(fd, BLOCKIO_TEST_SIZE) == -1) {
            USP_LOG_Error("%s: ftruncate failed: errno:%d", __FUNCTION__, errno);
            close(fd);
            return -1;
        }
    }
    
    memset(results, 0, sizeof(*results));
    
    if (mode & BLOCKIO_TEST_WRITE) {
        if (perform_blockio_write_test(fd, results) != 0) {
            close(fd);
            return -1;
        }
        
        // Ensure write data is actually written to storage before read test
        if (fsync(fd) == -1) {
            USP_LOG_Error("%s: fsync failed: errno:%d", __FUNCTION__, errno);
        }
        
        USP_LOG_Info("Write test completed, syncing data to storage...");
    }
    
    if (mode & BLOCKIO_TEST_READ) {
        // Clear file system caches if possible (Linux-specific)
        if (mode & BLOCKIO_TEST_WRITE) {
            USP_LOG_Info("Clearing file system caches to ensure accurate read test...");
            
            // Drop caches to ensure we're reading from storage, not cache
            // This requires root privileges, so we'll try but not fail if it doesn't work
            system("sync");
            system("echo 3 > /proc/sys/vm/drop_caches 2>/dev/null || true");
            
            // Also try to invalidate the file's page cache
            if (posix_fadvise(fd, 0, BLOCKIO_TEST_SIZE, POSIX_FADV_DONTNEED) != 0) {
                USP_LOG_Info("%s: posix_fadvise failed, cache may affect results", __FUNCTION__);
            }
            
            // Small delay to ensure cache operations complete
            usleep(100000); // 100ms delay
        }
        
        if (perform_blockio_read_test(fd, results) != 0) {
            close(fd);
            return -1;
        }
    }
    
    close(fd);
    return 0;
}

static void sendBlockIOTestOperationCompleteSignal(int requestInstance, char *status, 
                                                  double read_speed_mbps, double write_speed_mbps,
                                                  double read_iops, double write_iops,
                                                  double read_latency_us, double write_latency_us) {
   kv_vector_t *output_args = USP_ARG_Create();
   char speed_str[64];

   USP_ARG_Add(output_args, "Status", status);
   
   snprintf(speed_str, sizeof(speed_str), "%.2f", read_speed_mbps);
   USP_ARG_Add(output_args, "ReadSpeedMBps", speed_str);
   
   snprintf(speed_str, sizeof(speed_str), "%.2f", write_speed_mbps);
   USP_ARG_Add(output_args, "WriteSpeedMBps", speed_str);

   // coverity[leaked_storage]
   // operation complete handler would free the output_args created here
   USP_SIGNAL_OperationComplete(requestInstance, USP_ERR_OK, NULL, output_args);
}

void *BlockIOTestThreadMain(void *input) {
   int requestInstance = 0;
   int iterations = 0;
   blockio_test_mode_t mode = BLOCKIO_TEST_BOTH;
   char device_path[256] = {0};
   char status[256] = {0};
   blockio_test_results_t total_results = {0};
   int successful_iterations = 0;
   blockIOTestInput *blockIOTest = (blockIOTestInput *)input;

   requestInstance = blockIOTest->requestInstance;
   iterations = blockIOTest->iterations;
   strlcpy(device_path, blockIOTest->device_path, sizeof(device_path)-1);
   
   // Parse mode
   if (strcmp(blockIOTest->mode, "read") == 0) {
       mode = BLOCKIO_TEST_READ;
   } else if (strcmp(blockIOTest->mode, "write") == 0) {
       mode = BLOCKIO_TEST_WRITE;
   } else {
       mode = BLOCKIO_TEST_BOTH;
   }

   USP_LOG_Info("Block I/O Speed Test (Low-Memory Mode)");
   USP_LOG_Info("Device: %s", device_path);
   USP_LOG_Info("Block Size: %zu bytes", (size_t)BLOCKIO_BLOCK_SIZE);
   USP_LOG_Info("Test Size: %zu bytes (%.2f MB)", (size_t)BLOCKIO_TEST_SIZE, BLOCKIO_TEST_SIZE / (1024.0 * 1024.0));
   USP_LOG_Info("Iterations: %d", iterations);
   USP_LOG_Info("Mode: %s", (mode == BLOCKIO_TEST_READ) ? "Read" : 
                            (mode == BLOCKIO_TEST_WRITE) ? "Write" : "Both");

   // Initialize random seed
   srand(time(NULL));

   // Run test iterations
   for (int i = 0; i < iterations; i++) {
       USP_LOG_Info("Running iteration %d/%d...", i + 1, iterations);
       
       blockio_test_results_t iter_results;
       if (run_blockio_test_iteration(device_path, mode, &iter_results) == 0) {
           total_results.read_speed_mbps += iter_results.read_speed_mbps;
           total_results.write_speed_mbps += iter_results.write_speed_mbps;
           total_results.read_iops += iter_results.read_iops;
           total_results.write_iops += iter_results.write_iops;
           total_results.read_latency_us += iter_results.read_latency_us;
           total_results.write_latency_us += iter_results.write_latency_us;
           successful_iterations++;
           
           USP_LOG_Info("Iteration %d completed successfully", i + 1);
       } else {
           USP_LOG_Error("Iteration %d failed", i + 1);
           // If first iteration fails due to device not existing, return error immediately
           if (i == 0) {
               snprintf(status, sizeof(status)-1, "Error_DevicePathNotFound");
               free_blockio_test_buffer();
               sendBlockIOTestOperationCompleteSignal(requestInstance, status, 0, 0, 0, 0, 0, 0);
               return NULL;
           }
       }
   }

   if (successful_iterations > 0) {
       // Calculate averages
       total_results.read_speed_mbps /= successful_iterations;
       total_results.write_speed_mbps /= successful_iterations;
       total_results.read_iops /= successful_iterations;
       total_results.write_iops /= successful_iterations;
       total_results.read_latency_us /= successful_iterations;
       total_results.write_latency_us /= successful_iterations;
       
       snprintf(status, sizeof(status)-1, "Complete");
       USP_LOG_Info("Average Results (%d iterations):", successful_iterations);
       if (mode & BLOCKIO_TEST_WRITE) {
           USP_LOG_Info("Write Speed: %.2f MB/s, IOPS: %.2f, Latency: %.2f μs", 
                       total_results.write_speed_mbps, total_results.write_iops, total_results.write_latency_us);
       }
       if (mode & BLOCKIO_TEST_READ) {
           USP_LOG_Info("Read Speed: %.2f MB/s, IOPS: %.2f, Latency: %.2f μs", 
                       total_results.read_speed_mbps, total_results.read_iops, total_results.read_latency_us);
       }
   } else {
       snprintf(status, sizeof(status)-1, "Error_AllIterationsFailed");
       USP_LOG_Error("All test iterations failed");
   }

   // Clean up global buffer
   free_blockio_test_buffer();

   sendBlockIOTestOperationCompleteSignal(requestInstance, status,
                                         total_results.read_speed_mbps, total_results.write_speed_mbps,
                                         total_results.read_iops, total_results.write_iops,
                                         total_results.read_latency_us, total_results.write_latency_us);

   return NULL;
}

int vendorRegisterAsyncCommand(void)
{
   int err = USP_ERR_OK;
   static char *pingInputArgs[] = {"NumberOfRepetitions", "Host"};
   static char *pingOutputArgs[] =
      {"Status", "SuccessCount", "FailureCount", "AverageResponseTime"};
   static char *doMathInputArgs[] = {"Duration"};
   static char *doMathOutputArgs[] = {"NumberOfComputation"};
   static char *blockIOTestInputArgs[] = {"Mode", "DevicePath"};
   static char *blockIOTestOutputArgs[] = {"Status", "ReadSpeedMBps", "WriteSpeedMBps"};

   err |= USP_REGISTER_AsyncOperation(USP_ROBOT_PING_COMMAND_PATH,
                                      doPing, NULL);
   err |= USP_REGISTER_AsyncOperation_MaxConcurrency(USP_ROBOT_PING_COMMAND_PATH,1);
   err |= USP_REGISTER_OperationArguments(USP_ROBOT_PING_COMMAND_PATH,
                                          pingInputArgs,
                                          NUM_ELEM(pingInputArgs),
                                          pingOutputArgs,
                                          NUM_ELEM(pingOutputArgs));

   err |= USP_REGISTER_AsyncOperation(USP_ROBOT_DOMATH_COMMAND_PATH,
                                      doMath, NULL);
   err |= USP_REGISTER_AsyncOperation_MaxConcurrency(USP_ROBOT_DOMATH_COMMAND_PATH,1);   
   err |= USP_REGISTER_OperationArguments(USP_ROBOT_DOMATH_COMMAND_PATH,
                                          doMathInputArgs,
                                          NUM_ELEM(doMathInputArgs),
                                          doMathOutputArgs,
                                          NUM_ELEM(doMathOutputArgs));
   
   /* Register Asynchronous BlockIOTest() command */
   err |= USP_REGISTER_AsyncOperation(USP_ROBOT_BLOCKIOTEST_COMMAND_PATH,
                                      doBlockIOTest, NULL);
   err |= USP_REGISTER_OperationArguments(USP_ROBOT_BLOCKIOTEST_COMMAND_PATH,
                                          blockIOTestInputArgs,
                                          NUM_ELEM(blockIOTestInputArgs),
                                          blockIOTestOutputArgs,
                                          NUM_ELEM(blockIOTestOutputArgs));

   return err;
}

static bool isValidIPv4Address(char *ipAddr)
{
   struct sockaddr_in sa;
   int result = 0;

   memset(&sa, 0, sizeof(struct sockaddr_in));
    
   result = inet_pton(AF_INET, ipAddr, &(sa.sin_addr));

   return result != 0;
}

static int inet_cksum(u_short *addr, int len)
{
    register int nleft = len;
    register u_short *w = addr;
    register u_short answer;
    register u_int sum = 0;
    u_short odd_byte = 0;

    /*
     * Our algorithm is simple, using a 32 bit accumulator (sum),
     * we add sequential 16 bit words to it, and at the end, fold
     * back all the carry bits from the top 16 bits into the lower
     * 16 bits.
     */
    while (nleft > 1)  {
        sum += *w++;
        nleft -= 2;
    }

    /* mop up an odd byte, if necessary */
    if (nleft == 1) {
        *(u_char *)(&odd_byte) = *(u_char *)w;
        sum += odd_byte;
    }

    /*
     * add back carry outs from top 16 bits to low 16 bits
     */
    sum = (sum >> 16) + (sum & 0x0000ffff); /* add hi 16 to low 16 */
    sum += (sum >> 16);                     /* add carry */
    answer = ~sum;                          /* truncate to 16 bits */
    return (answer);
}

static ping_status_type_t pinger(pinger_t *pc)
{
   register struct icmp *icp;
   register int cc;
   ping_status_type_t status_type = pingStatusType_Complete;

   icp = (struct icmp *)pc->outpack;
   icp->icmp_type = ICMP_ECHO;
   icp->icmp_code = 0;
   icp->icmp_cksum = 0;
   icp->icmp_seq = pc->seq;
   icp->icmp_id = pc->id;            /* ID */

   cc = pc->datalen + 8;            /* skips ICMP portion */

   /* compute ICMP checksum here */
   icp->icmp_cksum = checksum((unsigned short *)icp, cc);

   /* Record sequence number for FW check smurf attack */
   if (sendto(pc->s, (char *)pc->outpack,
              cc, 0, (struct sockaddr *)&pc->whereto,
              sizeof(struct sockaddr_in)) < 0) {
      USP_LOG_Error("%s: sendto error: errno:%d", __FUNCTION__, errno);
      if (errno == EHOSTUNREACH || errno == ENETUNREACH)
      {
         status_type = pingStatusType_No_Route_To_Host;
      }
      else
      {
         status_type = pingStatusType_Internal_Error;
      }
   }

   return status_type;
}

static ping_status_type_t icmp_ping(unsigned int dst, int seq, int timeout)
{
   fd_set fdmask;
   int rc = 0;
   unsigned int packetlen, hold, cc, fromlen;
   pinger_t pc;
   struct sockaddr_in from, *to;
   struct timeval select_timeout;
   struct icmp *icp = NULL;
   char *packet = NULL;
   ping_status_type_t status_type = pingStatusType_Internal_Error;

   memset((char *)&pc, 0, sizeof(pc));
   pc.datalen = DEFDATALEN;

   to = (struct sockaddr_in *)&pc.whereto;
   to->sin_family = AF_INET;
   to->sin_addr.s_addr = dst;

   packetlen = pc.datalen + MAXIPLEN + MAXICMPLEN;
   if (!(packet = (char *)malloc(packetlen))) {
      USP_LOG_Error("%s: out of memory: errno:%d", __FUNCTION__, errno);
      return status_type;
   }

   if ((pc.s = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP)) < 0) {
      USP_LOG_Error("%s: socket error: errno:%d", __FUNCTION__, errno);
      free(packet);
      return status_type;
   }

   hold = 4096;
   if (setsockopt(pc.s, SOL_SOCKET, SO_RCVBUF, (char *)&hold, sizeof(hold)) < 0)
   {
      USP_LOG_Error("%s: setsockopt error: errno:%d", __FUNCTION__, errno);
      free(packet);
      close(pc.s);
      return status_type;
   }

   pc.seq = seq & 0xffff;
   pc.id  = getpid() & 0xffff;

   /* send the ping message */
   status_type = pinger(&pc);
   if (status_type != pingStatusType_Complete) {
      free(packet);
      close(pc.s);
      return status_type;
   }

   FD_ZERO(&fdmask);
   FD_SET(pc.s, &fdmask);
   select_timeout.tv_sec = 0;
   select_timeout.tv_usec = timeout * 1000;

   rc = select(pc.s + 1, (fd_set *)&fdmask,
               NULL, NULL, &select_timeout);

   if (rc > 0) {
      fromlen = sizeof(from);
      if ((cc = recvfrom(pc.s, (char *)packet, packetlen, 0,
                         (struct sockaddr *)&from, &fromlen)) <= 0) {
         if (errno == ECONNREFUSED)
         {
            /* A remote host refused to allow the network connection */
            status_type = pingStatusType_Other_Error;
         }
         else
         {
            status_type = pingStatusType_Internal_Error;
         }
      }
      else  {
         icp = (struct icmp *) (((packet[0] & 0xf) << 2) + packet);

         if ((icp->icmp_seq == pc.seq) && (icp->icmp_id == pc.id))
         {
            status_type = pingStatusType_Complete;
         }
         else
         {
            status_type = pingStatusType_Internal_Error;
         }
      }
   }
   else if (rc == 0)
   {
      USP_LOG_Error("%s: select timeout", __FUNCTION__);
      status_type = pingStatusType_Other_Error;
   }
   else
   {
      USP_LOG_Error("%s: select error: errno:%d", __FUNCTION__, errno);
      status_type = pingStatusType_Internal_Error;
   }

   free(packet);
   close(pc.s);

   return status_type;
}

static void sendPingOperationCompleteSignal
   (int requestInstance, char *status,
    unsigned int successCount, unsigned int failureCount,
    char *averageResponseTime)
{
   kv_vector_t *output_args = USP_ARG_Create();

   USP_ARG_Add(output_args, "Status", status);
   USP_ARG_AddUnsigned(output_args, "SuccessCount", successCount);
   USP_ARG_AddUnsigned(output_args, "FailureCount", failureCount);
   USP_ARG_Add(output_args, "AverageResponseTime", averageResponseTime);

    // coverity[leaked_storage]
    // operation complete handler would free the output_args created here
   USP_SIGNAL_OperationComplete(requestInstance, USP_ERR_OK,
                                NULL, output_args);
}

/* After complete Ping command, form output args and send
 * OperationComplete to agent to response to Ping() command
 */
void *PingThreadMain(void *input)
{
   int ip[4] = {0};
   int timeout = 300;  //300ms
   int requestInstance = 0;
   unsigned int dst = 0, i = 0;
   unsigned int numOfRepetitions = 0;
   unsigned int successCount = 0, failureCount = 0;
   char ipAddr[64] = {0};
   char status[256] = {0};
   char averageResponseTime[64] = {0};
   double time1 = 0, time2 = 0, responseTime = 0;
   struct timeval  tv1, tv2;
   pingInput *ipPing = (pingInput *)input;
   ping_status_type_t status_type = pingStatusType_Complete;

   strlcpy(ipAddr, ipPing->ipAddr, sizeof(ipAddr)-1);
   requestInstance = ipPing->requestInstance;
   numOfRepetitions = ipPing->numOfRepetitions;

   sscanf(ipAddr, "%d.%d.%d.%d", &ip[0], &ip[1], &ip[2], &ip[3]);
   dst = ((ip[0] & 0xFF) << 24) + ((ip[1] & 0xFF) << 16) + ((ip[2] & 0xFF) << 8) + (ip[3] & 0xFF);

   for (i = 1; i <= numOfRepetitions; i++)
   {
      gettimeofday(&tv1, NULL);
      time1 = (tv1.tv_sec) * 1000000 + (tv1.tv_usec);

      status_type = icmp_ping(htonl(dst), i, timeout);

      if (status_type == pingStatusType_Complete)
      {
         gettimeofday(&tv2, NULL);
         time2 = (tv2.tv_sec) * 1000000 + (tv2.tv_usec);
         responseTime += (time2 - time1);
         successCount++;
      }
      else
      {
         failureCount++;
      }
   }

   if (successCount > 0)
   {
      /* 1 ping or more is success => report ping is completed */
      snprintf(status, sizeof(status)-1, "Complete");
      snprintf(averageResponseTime, sizeof(averageResponseTime)-1,
               "%.3f milliseconds",
               (double)((responseTime / successCount) * 0.001));
   }
   else
   {
      /* all pings are failed => report the last ping status error */
      if (status_type == pingStatusType_No_Route_To_Host)
      {
         snprintf(status, sizeof(status)-1, "Error_NoRouteToHost");
      }
      else if (status_type == pingStatusType_Internal_Error)
      {
         snprintf(status, sizeof(status)-1, "Error_Internal");
      }
      else if (status_type == pingStatusType_Other_Error)
      {
         snprintf(status, sizeof(status)-1, "Error_Other");
      }
   }

   sendPingOperationCompleteSignal
      (requestInstance, status, successCount,
       failureCount, averageResponseTime);

   return NULL;
}

/* Receive Device.X_BROADCOM_COM_USP_ROBOT.Ping() command from agent.
 * Pass input information to thread to do ping asynchronously.
 */
int doPing(dm_req_t *req, kv_vector_t *input_args, int instance)
{
   int err = USP_ERR_OK;
   unsigned int numOfRepetitions = 0;
   char host[256] = {0};
   char ipAddr[64] = {0};
   struct addrinfo *res = NULL, hints = {.ai_family = AF_INET};
   pingInput input;

   USP_LOG_Info("%s: %s received Ping request from agent, instance = %d",
                __FUNCTION__, USP_ROBOT_NAME, instance);

   err = setUspRobotLastCmd("DoPing");
   if (err!= USP_ERR_OK)
   {
      printf("  %s: fail to set LastCmd, err %d\n", USP_ROBOT_NAME, err);
   }

   /* input argument, input name, default, min, max, input value */
   err = USP_ARG_GetUnsignedWithinRange(input_args, "NumberOfRepetitions", 10,
                                        1, 4294967295, &numOfRepetitions);

   strlcpy(host, USP_ARG_Get(input_args, "Host", ""), sizeof(host)-1);
   if (strlen(host) == 0)
   {
      err |= USP_ERR_INVALID_ARGUMENTS;
   }

   if (err != USP_ERR_OK)
   {
      sendPingOperationCompleteSignal
         (instance, "Error_Other", 0, 0, "");
      return USP_ERR_OK;
   }

   if (!isValidIPv4Address(host))
   {
      if (getaddrinfo(host, NULL, &hints, &res) < 0 || !res)
      {
         USP_LOG_Error("%s: Invalid IPv4 host = %s",
                       __FUNCTION__, host);
         err = USP_ERR_INVALID_VALUE;
      }

      if (res)
      {
         inet_ntop(AF_INET, &(((struct sockaddr_in *)res)->sin_addr),
                   ipAddr, sizeof(ipAddr)-1);
         if (!isValidIPv4Address(ipAddr))
         {
            USP_LOG_Error("%s: Invalid IPv4 Address format = %s",
                          __FUNCTION__, ipAddr);
            err = USP_ERR_INVALID_VALUE;
         }
         freeaddrinfo(res);
      }
   }

   if (err == USP_ERR_OK)
   {
      memset(&input, 0, sizeof(pingInput));
      input.requestInstance = instance;
      input.numOfRepetitions = numOfRepetitions;
      strlcpy(input.ipAddr, host, 
              sizeof(input.ipAddr)-1);
      OS_UTILS_CreateThread("DoPing", PingThreadMain, &input);
   }
   else
   {
      sendPingOperationCompleteSignal
         (instance, "Error_CannotResolveHostName", 0, 0, "");
      return USP_ERR_OK;
   }
   
   return USP_ERR_OK;
}


static void sendDoMathOperationCompleteSignal
   (int requestInstance, unsigned int numberOfComputation)
{
   kv_vector_t *output_args = USP_ARG_Create();

   USP_ARG_AddUnsigned(output_args, "NumberOfComputation", numberOfComputation);

    // coverity[leaked_storage]
    // operation complete handler would free the output_args created here
   USP_SIGNAL_OperationComplete(requestInstance, USP_ERR_OK,
                                NULL, output_args);
}

void *DoMathThreadMain(void *input)
{
   int i = 0;
   int requestInstance = 0;
   unsigned int duration = 0, interval = 0;
   unsigned int numberOfComputation = 0;
   long double result = 1.0f;
   double startTime = 0, currTime = 0;
   struct timeval  startTv, currTv;
   doMathInput *doMath = (doMathInput *)input;

   requestInstance = doMath->requestInstance;
   duration = doMath->duration;

   gettimeofday(&startTv, NULL);
   startTime = (startTv.tv_sec) * 1000000 + (startTv.tv_usec);

   while (interval < duration)
   {
      for (i = 0 ; i < 99 ; i++)
      {
          result = result * 15.0f;
      }

      numberOfComputation++;

      gettimeofday(&currTv, NULL);
      currTime = (currTv.tv_sec) * 1000000 + (currTv.tv_usec);
      interval = (unsigned int)((currTime - startTime) / 1000000);
   }

   printf("%s: %u computations in %u seconds\n",
          __FUNCTION__, numberOfComputation, duration);

   sendDoMathOperationCompleteSignal(requestInstance, numberOfComputation);

   return NULL;
}

/* Receive Device.X_BROADCOM_COM_USP_ROBOT.DoMath() command from agent.
 * Pass input information to thread to do math asynchronously.
 */
int doMath(dm_req_t *req, kv_vector_t *input_args, int instance)
{
   int err = USP_ERR_OK;
   unsigned int duration = 0;
   doMathInput input;

   err = setUspRobotLastCmd("DoMath");
   if (err!= USP_ERR_OK)
   {
      printf("  %s: fail to set LastCmd, err %d\n", USP_ROBOT_NAME, err);
   }

   /* input argument, input name, default, min, max, input value */
   err = USP_ARG_GetUnsignedWithinRange(input_args, "Duration", 10,
                                        1, 4294967295, &duration);
   if (err != USP_ERR_OK)
   {
      printf("  %s: Duration has invalid value\n", USP_ROBOT_NAME);
      sendDoMathOperationCompleteSignal(instance, 0);
      return err;
   }

   memset(&input, 0, sizeof(doMathInput));
   input.requestInstance = instance;
   input.duration = duration;

   OS_UTILS_CreateThread("DoMath", DoMathThreadMain, &input);

   return USP_ERR_OK;
}

/* Receive Device.X_BROADCOM_COM_USP_ROBOT.BlockIOTest() command from agent.
 * Pass input information to thread to do block I/O test asynchronously.
 */
int doBlockIOTest(dm_req_t *req, kv_vector_t *input_args, int instance)
{
   int err = USP_ERR_OK;
   int iterations = BLOCKIO_DEFAULT_ITERATIONS;
   char mode[16] = "both";
   char device_path[256] = {0};
   blockIOTestInput input;

   USP_LOG_Info("%s: %s received BlockIOTest request from agent, instance = %d",
                __FUNCTION__, USP_ROBOT_NAME, instance);

   err = setUspRobotLastCmd("DoBlockIOTest");
   if (err != USP_ERR_OK)
   {
      printf("  %s: fail to set LastCmd, err %d\n", USP_ROBOT_NAME, err);
   }

   strlcpy(mode, USP_ARG_Get(input_args, "Mode", "both"), sizeof(mode)-1);
   if (strcmp(mode, "read") != 0 && strcmp(mode, "write") != 0 && strcmp(mode, "both") != 0)
   {
      USP_LOG_Error("%s: Mode has invalid value: %s", __FUNCTION__, mode);
      sendBlockIOTestOperationCompleteSignal(instance, "Error_InvalidArguments", 0, 0, 0, 0, 0, 0);
      return USP_ERR_OK;
   }

   strlcpy(device_path, USP_ARG_Get(input_args, "DevicePath", ""), sizeof(device_path)-1);
   if (strlen(device_path) == 0)
   {
      USP_LOG_Error("%s: DevicePath is empty", __FUNCTION__);
      sendBlockIOTestOperationCompleteSignal(instance, "Error_InvalidArguments", 0, 0, 0, 0, 0, 0);
      return USP_ERR_OK;
   }

   /* Validate that device path exists before starting the test */
   struct stat st;
   if (stat(device_path, &st) == -1)
   {
      if (errno == ENOENT)
      {
         USP_LOG_Error("%s: Device path does not exist: %s", __FUNCTION__, device_path);
         sendBlockIOTestOperationCompleteSignal(instance, "Error_DevicePathNotFound", 0, 0, 0, 0, 0, 0);
      }
      else
      {
         USP_LOG_Error("%s: Cannot access device path: %s, errno: %d", __FUNCTION__, device_path, errno);
         sendBlockIOTestOperationCompleteSignal(instance, "Error_DevicePathAccessDenied", 0, 0, 0, 0, 0, 0);
      }
      return USP_ERR_OK;
   }

   memset(&input, 0, sizeof(blockIOTestInput));
   input.requestInstance = instance;
   /* iterations is not part of the user input now. The default value is
    * BLOCKIO_DEFAULT_ITERATIONS
    */
   input.iterations = iterations;
   strlcpy(input.mode, mode, sizeof(input.mode)-1);
   strlcpy(input.device_path, device_path, sizeof(input.device_path)-1);

   USP_LOG_Info("%s: Starting BlockIOTest with mode=%s, iterations=%d, device=%s", 
                __FUNCTION__, mode, iterations, device_path);

   OS_UTILS_CreateThread("DoBlockIOTest", BlockIOTestThreadMain, &input);

   return USP_ERR_OK;
}

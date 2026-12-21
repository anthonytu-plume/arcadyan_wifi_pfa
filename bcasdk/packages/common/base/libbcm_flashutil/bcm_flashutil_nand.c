/***********************************************************************
 * <:copyright-BRCM:2007:DUAL/GPL:standard
 * 
 *    Copyright (c) 2007 Broadcom 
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
#include <stdint.h> // types
#include <string.h>
#ifndef _GNU_SOURCE
#define _GNU_SOURCE /* for loff_t */
#endif
#include <fcntl.h>
#include <net/if.h>

#include "genutil_crc.h"
#include "bcm_flashutil.h"
#include "bcm_flashutil_private.h"
#include "bcm_flashutil_nand.h"


#include <sys/ioctl.h>
#include <sys/stat.h>
#include <unistd.h> // close

#include "board.h" /* in bcmdrivers/opensource/include/bcm963xx, for BCM_IMAGE_CFE */
#include "flash_api.h"
/* map getCrc32 used in bcm_ubi.h to our userspace impl genUtl_getCrc32 */
#define getCrc32 genUtl_getCrc32
#include "bcm_ubi.h"

#include <dirent.h>
#include <fcntl.h> // for open
#include <mtd/mtd-user.h>
#include <linux/jffs2.h>
#include <linux/errno.h>
#include <linux/kernel.h>
#include <inttypes.h>
#include <asm/setup.h>

#define IS_ERR_OR_NULL(x) ((x)==0)
#define IS_ERR(x) ((x)<0)
#define IS_NULL(x) ((x)==0)

#define ERROR -1
#define SUCCESS 0

#define NAND_CFE_RAM_NAME_LEN     strlen(NAND_CFE_RAM_NAME)
#define NAND_CFE_RAM_NAME_CMP_LEN (strlen(NAND_CFE_RAM_NAME) - 3)
#define NAND_CFE_RAM_RSVD_BLK     9

/* #define FLASHUTIL_DEBUG 1 */
#if defined(FLASHUTIL_DEBUG)
#define flashutil_debug(fmt, arg...) \
  fprintf(stderr, "%s.%u: " fmt "\n", __FUNCTION__, __LINE__, ##arg)
#else
#define flashutil_debug(fmt, arg...)
#endif
#define flashutil_print(fmt, arg...) \
  fprintf(stderr, "%s.%u: " fmt "\n", __FUNCTION__, __LINE__, ##arg)
#define flashutil_error(fmt, arg...) \
  fprintf(stderr, "ERROR[%s.%u]: " fmt "\n", __FUNCTION__, __LINE__, ##arg)

#define CRC_LENGTH 4

#define je16_to_cpu(x) ((x).v16)
#define je32_to_cpu(x) ((x).v32)

int get_mtd_device_name(const char * check __attribute__((unused)), char * device __attribute__((unused)))
{
    FILE *fp;
    char mtdn[MAX_MTD_NAME_SIZE];
    char line[MAX_MTD_NAME_SIZE];
    char name[MAX_MTD_NAME_SIZE];
    char compare[MAX_MTD_NAME_SIZE];

    if ( (fp = fopen("/proc/mtd","r")) == 0)
    {
        fprintf(stderr, "ERROR!!! Could not open /proc/mtd\n");
        return(0);
    }

    snprintf(compare, sizeof(compare), "%s%s%s", "\"", check, "\"");

    while(fgets(line, sizeof(line), fp))
    {
        sscanf(line, "%s %*s %*s %s", mtdn, name);

        if(!strncmp(name, compare, strlen(compare)))
        {
            fclose(fp);

            mtdn[strlen(mtdn) - 1] = 0; // get rid of trailing colon
            snprintf(device, MAX_MTD_NAME_SIZE, "%s%.10s", "/dev/", mtdn);

            return(1);
        }
    }

    fclose(fp);
    return(0);
}


static char *get_ubi_device_attr(const char *dev_name, const char *attr_name)
{
    char file_name[100];
    FILE *file;
    char *buf = NULL;
    size_t buf_size = 0;
    ssize_t len;

    if (snprintf(file_name, sizeof(file_name), "/sys/class/ubi/%s/%s", dev_name, attr_name) >= (int)sizeof(file_name))
    {
        return NULL;
    }

    /* Read one line from the attribute file */
    file = fopen(file_name, "r");
    if (!file)
        return NULL;
    len = getline(&buf, &buf_size, file);
    fclose(file);
    if (len < 0)
        return NULL;

    /* Remove newline if present */
    if (len > 0 && buf[len - 1] == '\n')
        buf[len - 1] = 0;

    return buf;
}


int get_ubi_device_name(const char * check __attribute__((unused)), char * device __attribute__((unused)))
{
    struct dirent *dirent;
    DIR *dir;
    int ret = 1;

    dir = opendir("/sys/class/ubi");
    if (!dir)
        return 1;

    while ((dirent = readdir(dir)))
    {
        char *name;
        int match;

        if (!strncmp(dirent->d_name, ".", 1) || !strncmp(dirent->d_name, "..", 2))
            continue;

        /* Read and compare the volume name */
        name = get_ubi_device_attr(dirent->d_name, "name");
        match = name && !strcmp(name, check);
        free(name);

        if (match)
        {
            /* Return failure if this is truncated */
            ret = snprintf(device, MAX_MTD_NAME_SIZE, "/dev/%s", dirent->d_name) >= MAX_MTD_NAME_SIZE;
            break;
        }
    }

    closedir(dir);
    return ret;
}


mtd_info_t * get_mtd_device_handle(const char * check, int * mtd_fd, int * mtdblock_fd)
{
    mtd_info_t * mtd;
    FILE *fp;
    char mtdn[MAX_MTD_NAME_SIZE];
    char line[MAX_MTD_NAME_SIZE];
    char name[MAX_MTD_NAME_SIZE];
    char compare[MAX_MTD_NAME_SIZE];

    if ( (mtd = malloc(sizeof(mtd_info_t))) == 0)
    {
        fprintf(stderr, "ERROR!!! Could not allocate memory for mtd structure!\n");
        return(0);
    }

    if ( (fp = fopen("/proc/mtd","r")) == 0)
    {
        fprintf(stderr, "ERROR!!! Could not open /proc/mtd\n");
        free(mtd);
        return(0);
    }

    snprintf(compare, sizeof(compare), "%s%s%s", "\"", check, "\"");

    while(fgets(line, sizeof(line), fp))
    {
        sscanf(line, "%s %*s %*s %s", mtdn, name);

        if(!strncmp(name, compare, strlen(compare)))
        {
            fclose(fp);

            mtdn[strlen(mtdn) - 1] = 0; // get rid of trailing colon

            snprintf(name, MAX_MTD_NAME_SIZE, "%s%.10s", "/dev/", mtdn);

            if ((*mtd_fd = open(name, O_RDWR)) < 0)
            {
                fprintf(stderr, "ERROR!!! Could not open %s\n", name);
                free(mtd);
                return(0);
            }

            if (ioctl(*mtd_fd, MEMGETINFO, mtd) < 0)
            { // cannot MEMGETINFO for mtdblock devices
                fprintf(stderr, "ERROR!!! Could not get MTD information!\n");
                close(*mtd_fd);
                free(mtd);
                return(0);
            }

            flashutil_debug("MTD info: \n"
              "type=0x%x, flags=0x%x, size=0x%x \n"
              "erasesize=0x%x, writesize=0x%x, oobsize=0x%x",
              mtd->type, mtd->flags, mtd->size,
              mtd->erasesize, mtd->writesize, mtd->oobsize);

            if (mtdblock_fd)
            { // proper writing whereby UBI takes care of erasing can only be done through mtdblock, does not work via mtd
                snprintf(name,MAX_MTD_NAME_SIZE,  "%s%.10s", "/dev/mtdblock", &mtdn[3]); // get rid of leading "mtd"

                if ((*mtdblock_fd = open(name, O_RDWR)) < 0)
                {
                    fprintf(stderr, "ERROR!!! Could not open %s\n", name);
                    close(*mtd_fd);
                    free(mtd);
                    return(0);
                }
            }

            return(mtd);
        }
    }

    fclose(fp);
    free(mtd);
    printf("%s:MTD partition/device %s not opened\n", check, __FUNCTION__);
    return(0);
}


void put_mtd_device(mtd_info_t * mtd, int mtd_fd __attribute__((unused)),  int mtdblock_fd __attribute__((unused)))
{
    flashutil_debug("mtd=%p, mtd_fd=%d", mtd, mtd_fd);
    free(mtd);
    close(mtd_fd);

    if(mtdblock_fd >= 0)
        close(mtdblock_fd);
}

/* Write data, must pass function an aligned block address */
int nandWriteBlk(mtd_info_t *mtd, int blk_addr, int data_len, unsigned char *data_ptr, int mtd_fd, int write_JFFS2_clean_marker)
{
#if !defined(CONFIG_CPU_BIG_ENDIAN)
   const unsigned short jffs2_clean_marker[] = {JFFS2_MAGIC_BITMASK, JFFS2_NODETYPE_CLEANMARKER, 0x0008, 0x0000};
#else
   const unsigned short jffs2_clean_marker[] = {JFFS2_MAGIC_BITMASK, JFFS2_NODETYPE_CLEANMARKER, 0x0000, 0x0008};
#endif
   struct mtd_write_req ops;
   int page_addr, byte, sts = 0;

   flashutil_debug("mtd=%p, blkaddr=0x%x, len=%d, data=%p, fd=%d, marker=%d",
     mtd, blk_addr, data_len, data_ptr, mtd_fd, write_JFFS2_clean_marker);

   for (page_addr = 0; page_addr < data_len; page_addr += mtd->writesize)
   {
      memset(&ops, 0x00, sizeof(ops));

      // check to see if whole page is FFs
      for (byte = 0; (byte < (int)mtd->writesize) && ((page_addr + byte) < data_len); byte++)
      {
         if ( *(unsigned char *)(data_ptr + page_addr + byte) != 0xFF )
         {
            ops.start = blk_addr + page_addr;
            ops.len = (int) mtd->writesize < (data_len - page_addr) ? mtd->writesize : (unsigned int) data_len - page_addr;
            ops.usr_data = (uint64_t)(unsigned long)(data_ptr + page_addr);
            break;
         }
      }

      if (write_JFFS2_clean_marker)
      {
         ops.mode = MTD_OPS_AUTO_OOB;
         ops.usr_oob = (uint64_t)(unsigned long)jffs2_clean_marker;
         ops.ooblen = sizeof(jffs2_clean_marker);
         write_JFFS2_clean_marker = 0; // write clean marker to first page only
      }

      if (ops.len || ops.ooblen)
      {
         if ((sts = ioctl(mtd_fd, MEMWRITE, &ops)) != 0)
         {
            break;
         }
      }
   }

   return(sts);
}

static int nandIsBadBlk(int blk_addr, int mtd_fd)
{
   loff_t offset = blk_addr;

   int ret = ioctl(mtd_fd, MEMGETBADBLOCK, &offset);  
   if ( ret > 0) {
       fprintf(stderr, "Bad block at 0x%x\n", blk_addr);
       return 1;
   }

   if( ret < 0 ) {
       /* bad block check not available?? Treat as bad block. We are only dealing with NAND */
       fprintf(stderr, "MTD get bad block failed at 0x%x, ret %d\n", blk_addr, ret);
       return 1;
   }
   return(0);
}

/* Erase the specified NAND flash block. */
int nandEraseBlk(mtd_info_t *mtd, int blk_addr, int mtd_fd)
{
   erase_info_t erase;

   erase.start = blk_addr;
   erase.length = mtd->erasesize;

   if (ioctl(mtd_fd, MEMERASE, &erase) < 0)
   {
      fprintf(stderr, "Could not erase block\n");
      return(-1);
   }
   flashutil_debug("mtd=%p, addr=0x%x, fd=%d", mtd, blk_addr, mtd_fd);

   return(0);
}

/* Note: the following functions is for CFEROM flashing debugging. */
int nandEraseBlk_print(mtd_info_t *mtd, int blk_addr, int mtd_fd)
{
   flashutil_print("mtd=%p, addr=0x%x, fd=%d", mtd, blk_addr, mtd_fd);
   return(0);
}

/***********************************************************************
 * Function Name: nandGetBootPartition
 * Description  : Returns the booted partition
 * Returns      : boot partition of 1 or 2, error if another value
 ***********************************************************************/
int nandGetBootPartition(void)
{
    int ret = -1;

    FILE *fp = NULL;
    char line[COMMAND_LINE_SIZE] = {0};
    static int cached_boot_partition = -1;

    if (cached_boot_partition != -1)
    {
        return cached_boot_partition;
    }

    /* Use get_rootfs_dev script */
    fp = popen("/etc/get_rootfs_dev.sh", "re");
    if (fp == NULL) {
        fprintf(stderr, "Failed to run /etc/get_rootfs_dev.sh command\n" );
        return 0;
    }

    if (fgets(line, COMMAND_LINE_SIZE, fp) != NULL)
    {
        if( strstr(line, "ubiblock"))
        {
            sscanf(line,"/dev/ubiblock0_" "%d", &ret);
            /* Translate from volume id to image number */
            //FIXME: Magic numbers
            if (ret == 4)
                ret = 1;
            else if (ret == 6)
                ret = 2;
            else
                ret = 0;
        }
        else
        {
            sscanf(line,"ubi:rootfs" "%d", &ret);
    	if ((ret != 1) && (ret != 2))
                ret = 0;
        }
    }
    pclose(fp);

    cached_boot_partition = ret;

    return(ret);
}

int nandGetSequenceNumber(int imageNumber)
{ /* NAND Flash */
    int seqNumber = -1;
    FILE *fp;

    /* first check if we already have the number in cache */
    if (imageNumber == 1)
        fp = fopen("/tmp/seqNumFirstImg", "r");
    else
        fp = fopen("/tmp/seqNumSecondImg", "r");

    if (fp != NULL)
    {
        int status;

        status = fread(&seqNumber, sizeof(seqNumber), 1, fp);
        fclose(fp);

        if (status == 1)
        {
            return(seqNumber);
        }
    }

    if (getImgSeqNum(imageNumber, &seqNumber))
        printf("%s: Error! Could not retrieve sequence number for image %d\n", __FUNCTION__, imageNumber);

    return seqNumber;
}

int nandFlashLoader(unsigned char *file_name, uint64_t file_size) 
{
    /* Prepare to flash the uboot boot loader. */
    int mtd_fd;
    mtd_info_t *mtd = get_mtd_device_handle("loader", &mtd_fd, 0);
    int address = 0;
    int status;
    FILE* file_ptr;
    unsigned char * image_ptr = NULL;
    int bytes_read = 0;
    int part_size;

    flashutil_debug("enter, image=%p, size=%d",
      image_ptr, file_size);

    if( !IS_ERR_OR_NULL(mtd) )
    {
        image_ptr = malloc(mtd->erasesize);
        if( !image_ptr )
        {
            printf("%s: Error, cannot allocate memory for writing\n", __FUNCTION__);
            put_mtd_device(mtd, mtd_fd, -1);
            return -1;
        }

        file_ptr = fopen((char*)file_name, "r");
        if( !file_ptr )
        {
            printf("%s: Error, cannot open %s\n", __FUNCTION__, file_name);
            free( image_ptr );
            put_mtd_device(mtd, mtd_fd, -1);
            return -1;
        }

        part_size = mtd->size;
        status = 0;

        flashutil_debug(">>>>>>>> partition size 0x%x, file size 0x%llx <<<<<<<<\n", part_size, file_size);

        while((file_size > 0) && (part_size > 0))
        {
            if (!status)
                bytes_read = fread(image_ptr, mtd->erasesize, 1, file_ptr); 

            status = -1;
            if( bytes_read )
            {
                if( nandIsBadBlk(address, mtd_fd) == 0 )
                {
                    int iterations = 3;
                    while(iterations--)
                    {
                        if (nandEraseBlk(mtd, address, mtd_fd) == 0)
                        {
                            if (nandWriteBlk(mtd, address, mtd->erasesize, image_ptr, mtd_fd, 0) != 0)
                            {
                                printf("ERROR WRITING LOADER AT ADDRESS 0x%x!!!\n", address);
                            }
                            else
                            {
                                status = 0;
                                break;
                            }
                        }
                        else
                        {
                            printf("ERROR ERASING LOADER BLOCK AT ADDRESS 0x%x!!!\n", address);
                        }
                    }
                }

                if (status)
                    printf("Skipping bad block at 0x%x\n", address);

            }

            flashutil_debug(">>>>>>>> %s file offset 0x%x to partition offset 0x%x <<<<<<<<\n", status ? "did not write" : "wrote", mtd->size - (int)file_size, address);

            address += mtd->erasesize;
            part_size -= mtd->erasesize;

            if (!status)
                file_size -= mtd->erasesize;
        }

        fclose(file_ptr);
        free(image_ptr);
        put_mtd_device(mtd, mtd_fd, -1);

    }
    else
    {
        flashutil_error("Failed to get loader mtd device!!!");
        return -1;
    }

    printf("Flashing loader finished\n");

    return(0);
}

uint64_t nandGetAvailImgSpace( int update_img_idx )
{ 
    char sysfs_path[128];
    uint64_t erase_blk_size = 0;
    uint64_t avail_erase_blks = 0;
    uint64_t avail_size = 0, r;
    
    snprintf(sysfs_path, sizeof(sysfs_path), "/sys/class/ubi/ubi0/eraseblock_size"); 
    if ((erase_blk_size = getSysfsBytes(sysfs_path)) > 0x100000)
    {
        fprintf(stderr, "ERROR!!! block size larger than maximum sanity check block size!\n");
        return(0);
    }

    snprintf(sysfs_path, sizeof(sysfs_path), "/sys/class/ubi/ubi0/avail_eraseblocks");
    avail_erase_blks = getSysfsBytes(sysfs_path);
    avail_size = erase_blk_size * avail_erase_blks;

    /* Bootfs size */
    snprintf(sysfs_path, sizeof(sysfs_path), "/sys/class/ubi/ubi0_%d/reserved_ebs", (update_img_idx==1?3:5));
    avail_erase_blks = getSysfsBytes(sysfs_path);
    r = erase_blk_size * avail_erase_blks;
    if (avail_size > UINT64_MAX - r) {
         printf("Variable named avail_size will be overflowed!\n");
    }else{
         avail_size += r;
    }
    
    /* Rootfs size */
    snprintf(sysfs_path, sizeof(sysfs_path), "/sys/class/ubi/ubi0_%d/reserved_ebs", (update_img_idx==1?4:6));
    avail_erase_blks = getSysfsBytes(sysfs_path);
    r = erase_blk_size * avail_erase_blks;
    if (avail_size > UINT64_MAX - r) {
         printf("Variable named avail_size will be overflowed!\n");
    }else{
         avail_size += r;
    }

    return avail_size;
}

uint64_t nandGetAvailLoaderSpace(void) 
{
    uint64_t loader_size = 0;
    int mtd_fd;
    mtd_info_t *mtd = get_mtd_device_handle("loader", &mtd_fd, 0);

    if (mtd)
    {
        loader_size = mtd->size;
        put_mtd_device(mtd, mtd_fd, -1);
    }

    return loader_size;
}

int get_mtd_master_size(unsigned int *psize __attribute__((unused)))
{
    FILE *fp;
    char line[256]={0};
    char *mtd_master = NULL, *mtd_end = NULL;
    mtd_info_t *mtd;
    int mtd_fd;

    fp = fopen("/proc/cmdline","r");
    if (fp == NULL)
    {
       fprintf(stderr, "Could not open /proc/cmdline");
       return 0;
    }
    /* Search for 'mtdparts=' from cmdline for mtd master*/
    while(fgets(line, sizeof(line), fp))
    {
        if ((mtd_master = strstr(line, "mtdparts=")))
            break;
    }
    fclose(fp);

    if (!mtd_master)
    {
       fprintf(stderr, "failed to find mtd master from cmdline");
       return 0;
    }
    mtd_master += 9;
    mtd_end = strchr(mtd_master, ':');
    if (!mtd_end)
    {
       fprintf(stderr, "invalid mtd master format %s", mtd_master);
       return 0;
    }
    *mtd_end = '\0';
    mtd = get_mtd_device_handle(mtd_master, &mtd_fd, 0);
    *psize = 0;
    if (mtd)
    {
        *psize = (mtd->size/1024);
        put_mtd_device(mtd, mtd_fd, -1);
    }

    return(0);
}


int getNandMetadata( char * data, int size , int mdata_idx)
{
    char mdata_fname[128];
    FILE * mdata_fh;
    int num_bytes = 0;
    snprintf(mdata_fname, sizeof(mdata_fname), "/dev/ubi0_%d", mdata_idx);
    mdata_fh = fopen(mdata_fname, "r");
    
    if( mdata_fh )
    {
        num_bytes = fread(data, 1, size, mdata_fh);

        if( ferror(mdata_fh) || (num_bytes <= 0))
        {
            printf("%s: Error fread metadata%d!\n", __FUNCTION__, mdata_idx);
            num_bytes = 0;
        }

        fclose(mdata_fh);
    }
    else
    {
        printf("%s: Error fopen metadata%d!\n", __FUNCTION__, mdata_idx);
    }

    return num_bytes;
}

int setNandMetadata( char * data, int size, int mdata_idx )
{
    FILE * mdata_fh = fopen("/var/mdata.tmp", "w");
    char cmd[128];
    int rc = 0;
    if( mdata_fh ) 
    {
       fwrite(data, 1, size, mdata_fh);
       fclose(mdata_fh);
    }
    else
    {
        printf("%s: Error writing metadata!\n", __FUNCTION__);
        return -1;
    }

    /* Create Metadata device if it doesnt exist */
    snprintf(cmd, sizeof(cmd), "/dev/ubi0_%d", mdata_idx) ;
    if( access( cmd, F_OK ) ) 
    {
        snprintf(cmd, sizeof(cmd), "ubimkvol /dev/ubi0 -s %d -n %d -N metadata%d --type=static", size, mdata_idx, mdata_idx);
        flashutil_debug("=> %s\n", cmd);
        rc = system(cmd);
        if( rc )
            goto err_exit;

        /* Wait for mdev to catchup */
        snprintf(cmd, sizeof(cmd), "/dev/ubi0_%d", mdata_idx);
        if( !flashDevNodeExists(cmd, 1) )
        {
            fprintf(stderr, "ERROR!!! %s doesnt exist!\n", cmd);
            rc = -1;
            goto err_exit;
        }
    }

    /* Update volume with metadata */
    snprintf(cmd, sizeof(cmd), "ubiupdatevol /dev/ubi0_%d /var/mdata.tmp", mdata_idx);
    flashutil_debug("=> %s\n", cmd);
    rc = system(cmd);
    rc |= system("rm -rf /var/mdata.tmp");
    if (rc < 0)
    {
       fprintf(stderr, "ERROR!!! ubi command failed!\n");
    }

err_exit:
    return rc;
}

/***********************************************************************
 * Function Name: nandIsBootDevice
 * Description  : Determines whether boot device is nand
 * Returns      : 0 - bootdevice is not nand, 1 - bootdevice IS nand 
 ***********************************************************************/
int nandIsBootDevice(void)
{
    int found = 0;
    FILE *fp;
    char line[COMMAND_LINE_SIZE]={0};
    fp = popen("/etc/get_rootfs_dev.sh", "re");
    if (fp == NULL) {
    	printf("Failed to run /etc/get_rootfs_dev.sh command\n" );
    	return 0;
    }

    if(fgets(line, sizeof(line), fp))
    {
        if ( strstr(line, "ubiblock") || strstr(line, "ubi:rootfs") )
            found = 1;
    }
    pclose(fp);
    return found;
}


/***********************************************************************
 * Function Name: nandIsLegacyFlashLayout
 * Description  : Determines whether boot device is using legacy flash layout
 * Returns      : 1 - flashlayout is legacy 
 ***********************************************************************/
int nandIsLegacyFlashLayout(void)
{
    FILE *fp;
    char line[256]={0};
    char *mtd_name = "\"loader\"";
    char name[MAX_MTD_NAME_SIZE]={0};
    int legacy_layout = 1;

    fp = fopen("/proc/mtd","r");
    if (fp == NULL)
    {
       fprintf(stderr, "Could not open /proc/mtd");
       return ERROR;
    }

    /* Search for 'loader' partition from new flash layout */
    while(fgets(line, sizeof(line), fp))
    {
        sscanf(line, "%*s %*s %*s %s", name);

        if(strncmp(mtd_name, name, sizeof(name)) == 0)
        {
            legacy_layout = 0;
            break;
        }
    }
    fclose(fp);
    return legacy_layout;
}

int nandGetBootedValue(void)
{
    if (nandGetBootPartition() == 1)
        return(BOOTED_PART1_IMAGE);
    else
        return(BOOTED_PART2_IMAGE);
}


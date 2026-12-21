/***********************************************************************
 *
 *  Copyright (c) 2011  Broadcom Corporation
 *  All Rights Reserved
 *
 * <:label-BRCM:2011:DUAL/GPL:standard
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


#ifndef _BCM_FLASHUTIL_NAND_H_
#define _BCM_FLASHUTIL_NAND_H_

#include <stdint.h>
#include <mtd/mtd-user.h>



/* Used by bcm_imgif, bcm_imgutil, image.c*/
mtd_info_t *get_mtd_device_handle(const char *check, int *mtd_fd, int *mtdblock_fd);
void put_mtd_device(mtd_info_t *mtd, int mtd_fd, int mtdblock_fd);
int get_mtd_device_name(const char * check __attribute__((unused)), char * device __attribute__((unused)));
int get_mtd_master_size(unsigned int *psize);
int get_ubi_device_name(const char * check __attribute__((unused)), char * device __attribute__((unused)));


/* Used by bcm_flashutil.c */
int nandGetSequenceNumber(int imageNumber);
int nandWriteBootImageState( int newState );
int nandReadBootImageState( void );
int nandUpdateSequenceNumber(int incSeqNumPart, int seqPart1, int seqPart2);
int nandIsBootDevice(void);
int nandGetBootedValue(void);
int nandGetBootPartition(void);
int nandSetImgValidStatus( int img_idx, int valid);
int nandIsLegacyFlashLayout(void);
uint64_t nandGetAvailImgSpace( int update_img_idx );
uint64_t nandGetAvailLoaderSpace(void);
int getNandMetadata( char * data, int size , int mdata_idx);
int setNandMetadata( char * data, int size, int mdata_idx );
int nandFlashLoader(unsigned char *file_name, uint64_t file_size);

#define RSA_S_MODULUS       2048                 /* Bits in a key modulus     */
#define RSA_S_MODULUS8      (RSA_S_MODULUS/8)    /* Bytes in a key modulus    */

#endif /* _BCM_FLASHUTIL_NAND_H_ */

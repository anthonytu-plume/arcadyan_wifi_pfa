/******************************************************************************
 *
 * <:copyright-BRCM:2018:proprietary:standard
 * 
 *    Copyright (c) 2018 Broadcom 
 *    All Rights Reserved
 * 
 *  This program is the proprietary software of Broadcom and/or its
 *  licensors, and may only be used, duplicated, modified or distributed pursuant
 *  to the terms and conditions of a separate, written license agreement executed
 *  between you and Broadcom (an "Authorized License").  Except as set forth in
 *  an Authorized License, Broadcom grants no license (express or implied), right
 *  to use, or waiver of any kind with respect to the Software, and Broadcom
 *  expressly reserves all rights in and to the Software and all intellectual
 *  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 *  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 *  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 * 
 *  Except as expressly set forth in the Authorized License,
 * 
 *  1. This program, including its structure, sequence and organization,
 *     constitutes the valuable trade secrets of Broadcom, and you shall use
 *     all reasonable efforts to protect the confidentiality thereof, and to
 *     use this information only in connection with your use of Broadcom
 *     integrated circuit products.
 * 
 *  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *     PERFORMANCE OF THE SOFTWARE.
 * 
 *  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *     LIMITED REMEDY.
 * :>
 *
 *****************************************************************************/

#include <err.h>
#include <errno.h>
#include <inttypes.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include <tee_client_api.h>

#include "sec_key_lib.h"

uint8_t sample_cert[] = "\
>>start*****************************************************************************  \n \
 ********************************************************************************end<<\n \
";


#define RSA_KEY_SIZE 1024

#if (RSA_KEY_SIZE==1024)
uint8_t test_priv_key[] = "-----BEGIN RSA PRIVATE KEY-----MIICWwIBAAKBgQC7hf6yAwSyXf+vzay1TaZy9HpQO/V87KssobUda4QKoivwDJHI31S0vsHUQk3hd8u4fNhCSvvXhjN6VjOWHn09LTZXBx0eO5kJjiAdiTrCC/dZ9/fyzxQN9P/TFVSCwBdETYk638Cz5pe4jWKk1zpW1+mlGWtMU+R7woFN5TGkPQIDAQABAoGAXv2bbTUWNfxjvvxi1lyFSooJQ4d77VI9y5gGlOaXtoM72pejaaunzv8qVIlZxjLW4ZdsPPia5iw2+2ubKho7udjXXSn+KtL/aLRrO99FN9xvQyYZvrjzew8/PjAc9SaJE1EsWZBIl5eyIhgoxKLlueKxQXMtqAhCS6dGqNDPqYkCQQDuvqac9GStQbOch4Nf1jjm9TnaJ0SQRSeR8FOuqUTedtCnUd5JaXWLHZjs0PxTfP1T3UL3T63WYklJ7Ptf8na3AkEAyROgjL3i1VhXKdfFXzmDaPeUYIbI2A+o0HNo45VRAmH14D0bzrGe/kPOhHZapf2QO2YoQ6S/ZxzHWUzGsA5oqwJAS7t0dLNdwEvoIs4l0V/N+w1tBZORP0aAj92xXeVZ8Eu2Um042wa1/6Qq32xHrmAmp9S3KmY/GZNh9i5TaxMprwJABQtE/8LTqd5pcVdEUDs1HLD5O+KlryXVakU64FqiiZjDfjiKNgkmn+I7j/8YDwnpUFQjtm6vjnqeVZMjeM8juQJAcKv9zoT/QnpQp/7q4bOEbMDbm04uLlT7Lr85etOVExFzjkbMBD0dD2mih5r3HxVPmOFMfKlO8L+6k2Ooo5yzCw==-----END RSA PRIVATE KEY-----";
uint8_t test_publ_key[] = "-----BEGIN PUBLIC KEY-----MIGfMA0GCSqGSIb3DQEBAQUAA4GNADCBiQKBgQC7hf6yAwSyXf+vzay1TaZy9HpQO/V87KssobUda4QKoivwDJHI31S0vsHUQk3hd8u4fNhCSvvXhjN6VjOWHn09LTZXBx0eO5kJjiAdiTrCC/dZ9/fyzxQN9P/TFVSCwBdETYk638Cz5pe4jWKk1zpW1+mlGWtMU+R7woFN5TGkPQIDAQAB-----END PUBLIC KEY-----";

#elif (RSA_KEY_SIZE==2048)
uint8_t test_priv_key[] = "-----BEGIN RSA PRIVATE KEY-----MIIEpAIBAAKCAQEA6KLq3QHjXABmE+yMeX9lqJkAOsyaErRf97pRWnzuyqh2n5/f/EfmZvUdI4FflPrMyvJA05J1xrVwrOO5Lh4+3pAOii/325ANaqmGg/cLbL/64DWTBkeOlJnnsrWYsu9gu5Whi/bwJPjIXyzS5O/b9U5khG1gqSq1YFHdnZ8J+iHmLYiI/nxiDdeCqHVzOs4VYnPf0IvAwUZ0VTeS6ZNCzeyFFxVlo0E5lhOUK35/IFCXYIsOyPAeiDU0hkfAB8BtTl4oEIAAVnHT2pvu+av3slkKiHEqs/tecVm1w6ox5M9fno1HUmB+XonxCd9hnWhR5ZAwDF7s74EgTY0Fe4kMZQIDAQABAoIBADryPQyvE8sWFsdpotaOX1XvHs3HVirzJXYB8ec5zM/xC826lui31zuzVCTQ/UUkn4u1ApQZglpNUzWbpip3Y3rFicmeCfHKeHvUZM8/Y9e0dX8mVBC9RPWGYd04gm6klSAy8/IhKgxUNYFYPD/iPxvTN0kO5fU3ayny1HLB/6cvQBQAvPPKocQhHlUjKdR00/MNxYn65Hcxlh3mJxSd5Qnt4/gK261EOJpe9sylP9q+5JylLl50j2FJ/xwT3u9AQespBBi+6VTrA4M8E6NAV+UW+cJcxVi2qlOa8tNY5pIr8Bp0QJt0wFSWMOlxJTVh/CSuL3KLjd4+d/qBRnX2vGkCgYEA9nFb7Sk5NXHnFUo5WIk0k1sbjoAOlRoLm2mwCF7xpY9x52F+LT2UYnF3BLhnmWE60SfH8vpLQ7HmoY6iSTKXz3gWuweWAmEh0cbgT2GwlXs+qwLX+rXeETPVpotVrKNR790wvyzdvUmYsSlblSk3GwKJjgQthXdyHbFRFfU/gIsCgYEA8ah9nwAoDHhgP6PUtXo2/iFXQpx71n5Iq7pZD9klXZvqyQeXeKZNE9exG37d2aEirA1iZzKWdW6omRoSIdd7yKwGQg7xDSlCb29nSKg7GKCg2aiVtToFc86ngocsIa6Y70V42avjM2MYEzTuvuEqcElCsTCw637l8DA9hibX1M8CgYBjrvS9GHigiqMrNGu/yTfwBuE9ocTEQNXDFlvy9tyN2Fj9e6z7BbaYn0bCLQkSvIZ7BblWKjH5fuNIJBa2vvUzIWMoYegmrD1uyh//XAd+X2y45ZyRN7FMigf4ptGP1DwXZwQJwE8s+rD9sDnwOsyka0FSpZP4MZmCMzAWTq5SAwKBgQCYaNCZmCqp+r2RRY1gy2yliHeVTkYYOFsy23tSMHyNdkl0cjJI6HGSQyWzFqdqm2LXqjVWqqQT+i+hJ70p1NJ/9GaaAPxsdYot58/3Fgr3dE8eF2IcAzTvHfWtr/zYXVqdBW67sdnATg4gBvFQN4hhewLx56idTdJNUs9qrVLQJwKBgQDG2HBi+XQwDUImcHsUr9z184I0al39OjIj4vYFFK0bsCucwqKNY97pfV+79jRkVjqWPEyL1mxiMOBV+hPE9Vy9t+FFXtUbvSnmd5M1SxUpzCAAnapS+WpeeO8k5vRF14MkbnjEdkMdlyIhcprmKUmp3FWu7UGOWpcyYr+xJKYXlA==-----END RSA PRIVATE KEY-----";
uint8_t test_publ_key[] = "-----BEGIN PUBLIC KEY-----MIIBIjANBgkqhkiG9w0BAQEFAAOCAQ8AMIIBCgKCAQEA6KLq3QHjXABmE+yMeX9lqJkAOsyaErRf97pRWnzuyqh2n5/f/EfmZvUdI4FflPrMyvJA05J1xrVwrOO5Lh4+3pAOii/325ANaqmGg/cLbL/64DWTBkeOlJnnsrWYsu9gu5Whi/bwJPjIXyzS5O/b9U5khG1gqSq1YFHdnZ8J+iHmLYiI/nxiDdeCqHVzOs4VYnPf0IvAwUZ0VTeS6ZNCzeyFFxVlo0E5lhOUK35/IFCXYIsOyPAeiDU0hkfAB8BtTl4oEIAAVnHT2pvu+av3slkKiHEqs/tecVm1w6ox5M9fno1HUmB+XonxCd9hnWhR5ZAwDF7s74EgTY0Fe4kMZQIDAQAB-----END PUBLIC KEY-----";

#elif (RSA_KEY_SIZE==4096)
uint8_t test_priv_key[] = "-----BEGIN RSA PRIVATE KEY-----MIIJKAIBAAKCAgEAtN9MSuXsBulYCCpIRTxFmG1ZpSaeZ8NI6Eh3GAqOEOTAePIF0jSmnC8GbK7R+1jWAOlGZUAmfZn1UDuPK4RZPmtz/AG5sh+wj7rZ6K1WNf9ixGIDGY33dvZgbOwsddeeoSnNbTJ8R0ffv/9h7gf+rEAVGNGwt5QPJsjz8kJ4B/XUHL5CsR8AlAIKje1ZRG0xobVUjwy1Ov4gq4Gy5gKO96CqPkbLJftUEIRnv5O6xh+Iy58BuEoZxOSUdlZjfEOlP4G42Ax3MYcPC7FpkLcqak7L7oKZdq+CBnGFUsfcAHdfdZl1V6lI9dHiZKRgbmnUTpkHm+QuhnJPDVKJ/BpUPl35nxYpM23+6s5/OpzR3AjFmxfE+Y6unRTCF9+nfFlQZL7ae9TUzgU9xNPf7YGxFGgxRS2wj34TWyQieCEqpMSoGHK1hAHttBUTI2HoWpgabn734Kp1fI+C1Eh+mIXJRSJu2PsdDNQ4dPJFXDJYYAKpH/I7IGX2nVF51Bq9QY0FdD9XCnrDlCilg7z2kLkewIBHqKZuWDlxaZLcnd0mfAiUVIn89rlXSqAHYUmmCxPeh9Mi/diHNUidn7c9eyyP9gsw8Q0gxvvJFi3q0rzQEinQ/ZyjLcQ2S9Snyvi2AaWqTKo2Gr0MuLF/usw9hFVBkZRAowNi0HuMXT8ep9DccxMCAwEAAQKCAgBms8ihWs7b2dHHySKCVcf61lSpxzT5HFUguE0PlKa4hvuXcW3Gv2i/lKAkRFwtSXMyz0LOqU9x0GMQLNGN1zfJjsAsH1qu/vmFk4a6bPpf7OTLOBAkiY0zupBkKPLR8x46yv6/e4RAAVrWrY+Q1m9QpY6VKjQa+XJlBoQmUoHPm1HXBF3gLwdoA4S0tEoU5Z/h/5HFLGUX20b3u8y2eEtv5oXkmNQve/du7Y/vo1XRvAQ0AtS6LTFWsKhwTXtuCwcg+WrZGrLvp43uiM21g5wNAzMe+n9jeiLtv7YBnESa6y2EHCAaJ6CrHINdvEyZRXRtMM22Qin845lpqi15vgWI86GSIzWuhYARP+40JDwq80G+vTIAWPR0/OXXZs3VTZHu0JVvfsRRd2No9slt4BdV8PhnXH185cXMIBoK5bkwyo1BDaTLuhq+ueAP52eAZ9VzQcSpavTR+wmPjVRPOt93NSIpGcd1/LQFYieLoi6ZBbkCnUdWGZ69NKB4ocVVV01DMpiXCNREeRDN3CT76e35LO2DcwBf8xjwDtXKhKU/EnvykDCAcJSACruQWKy2vBGkn/uqxStNTfo2wlAZOKLvCbejF9MeHZIuwXHtCGrZjGuzo4MuNUZw6m81b1EzS3FrMuREympxV2k6pEFE/KLySXUufIfKaOe8Qq9IBxGJEQKCAQEA4vZGKmY1KzF7Fkm2dl88hnN2NpSV9jqzQXaP3J3vlJR54ZcVQ38YRNJjsNs8sminxgVnjhPfPaQu1Avv4IMc6F+IDOZdfI3yvdyd7+7HvP9o3j7HW7+bRfqxH6nF5hPVS6+JGQDmTjMt0dbQaozHoQc8gigTWvg2/fPMaIBbONOTAlfygBzii9KHKeWtab+Wi9nBWlLCyunwFOmGGcCh7u3jCR+2shcz4x8C0OYRThHPjclF6OmZ8ilOyterFPkOQaTqxK/EzcTyUCPkvsoTnL4sLQdvbeVFpUY62q1DnnrFFBBrMsulEWuwl4w71OG7BKzy26D3rd9WGKwqRTeFSQKCAQEAzANwOQLCaqEyfmDegcoHyGcOpWcVL3SDJGrILz/CFllAazdcfrh9DCXXRF3VzZbSIPm00q9lxkC5gvIV64BrEoNGXPooS+os1SWupiwfykXaG5aTwUps8DbCArNC9/47tcy7YwD8VN/t72WD0q1BjGae7LiZXhcR9LABgNEuv/1VCe0GNPqSO9Zwx73xkIiMk834dus//ojiPrH/kNKfbakF1ZGfF9DveBxAlhb7gfsU5YbF2Nu+kJS9ebTr2+A9vWg/HB3WhpeaVmv9GpEGiwBI6hpMHeNMOWkI6Fm4rayJQYyN5wGk51nYC5+kmjaqe3cnMKn9ZYdnYAtEq/khewKCAQBoLyzeYbSec0RRYt0DUYxzG6V0QJjmQuPudQJs/4Lu7YlVaQk1xq3ZScrBcKJYM3pwiCKVMcIUhb2JUUF4CjfG47OMWGMpve9kAFXvweimdYgqHR9emoIoiX+tTT2u9APBjn6cn7EYzJ2H6dgaUS2CWdQI22SnKbH0uWlnvyQg3d5qAP0smhXUoXuyW+BS3sO4xujfEYahpumyb9BDGg47o6/IjGpNLiF/bMjaJAJll/9y0qXo2PL2Gsg0jPPX2MwWjiHGz/jDjFi/OPrUKeb+2L1mnjckd06VI7v4jfiwUyMMpszOsHTBnnGd353HhydWah3BfA62HgNjqARvaaEhAoIBAQDIN/+lE941w6nIec0lV184AFxRW89g2VnzHZEFPe9++2zLTHPMMccXavPPNsAjmobysd4SfuzFGrR1nJyCmW97pbYifaeaiWIidW7nypoQa2lYdfjgU+iB/1t8Ru3McIetLhYhXdBGg9YBgoFS+5I+9l+2NpzdyIpot2tiPulApqEUsrfKurdVXmkkvncav8gnLpdQLiSJ61EO8qW8PdkVSDJfnSCjwPujxyZjpn6C3CVv9UqqP07QmgkyLqrjCTnOb0awk1/8i0B+3FB0CCyBsm/cwJ4/Htmp5jlFvvgOCixSVlzVf7mVC4mKLszeRBQgQ5oEmnADelWr3qMwm7mNAoIBAAZ9LLwhYK86Bgg97POVQcOY7nX514Jr14rYpOA3HjmH5nGvF0YY/8LgnlJR48WkqQ9IQlJrchVaqahF2WGF8BBRItjPTlCdR8mNbHrTtuRhSIpte1C6dbqsjqeBz5ZyW15ILJA16wS6Lm3kX4PqcpS+I8YZTKLuMj8tue8nIFlhImBalfMIwOFACr9VNzEMNxwJv49USV9Wt+K8oqpANmprKlA9z2C0aOE+P7sF01KJWqNeXWbRb/90Xyvqz2HiHUUjAnnkIBiqp5BZQhpPNbJTyHxaqglzeE3Z54VEJnqyBAtCpNNXWrUUhVY72mTLyF2uljzXQLgb9FR+gnw0+d8=-----END RSA PRIVATE KEY-----";
uint8_t test_publ_key[] = "-----BEGIN PUBLIC KEY-----MIICCgKCAgEAtN9MSuXsBulYCCpIRTxFmG1ZpSaeZ8NI6Eh3GAqOEOTAePIF0jSmnC8GbK7R+1jWAOlGZUAmfZn1UDuPK4RZPmtz/AG5sh+wj7rZ6K1WNf9ixGIDGY33dvZgbOwsddeeoSnNbTJ8R0ffv/9h7gf+rEAVGNGwt5QPJsjz8kJ4B/XUHL5CsR8AlAIKje1ZRG0xobVUjwy1Ov4gq4Gy5gKO96CqPkbLJftUEIRnv5O6xh+Iy58BuEoZxOSUdlZjfEOlP4G42Ax3MYcPC7FpkLcqak7L7oKZdq+CBnGFUsfcAHdfdZl1V6lI9dHiZKRgbmnUTpkHm+QuhnJPDVKJ/BpUPl35nxYpM23+6s5/OpzR3AjFmxfE+Y6unRTCF9+nfFlQZL7ae9TUzgU9xNPf7YGxFGgxRS2wj34TWyQieCEqpMSoGHK1hAHttBUTI2HoWpgabn734Kp1fI+C1Eh+mIXJRSJu2PsdDNQ4dPJFXDJYYAKpH/I7IGX2nVF51Bq9QY0FdD9XCnrDlCilg7z2kLkewIBHqKZuWDlxaZLcnd0mfAiUVIn89rlXSqAHYUmmCxPeh9Mi/diHNUidn7c9eyyP9gsw8Q0gxvvJFi3q0rzQEinQ/ZyjLcQ2S9Snyvi2AaWqTKo2Gr0MuLF/usw9hFVBkZRAowNi0HuMXT8ep9DccxMCAwEAAQ==-----END PUBLIC KEY-----";
#else
#error "Unsupported RSA key size"
#endif

static uint8_t iv[16];
static uint32_t iv_len;

/* This UUID is generated with uuidgen
   the ITU-T UUID generator at http://www.itu.int/ITU-T/asn1/uuid.html */
#define TA_SEC_KEY_UUID { 0x8aaaf201, 0x2450, 0x11e4, \
      { 0xab, 0xe2, 0x00, 0x02, 0xa5, 0xd5, 0xc5, 0x1b} }


/* The TAFs ID implemented in this TA */
int main(int argc, char *argv[])
{
   TEEC_Result res;
   TEEC_Context ctx;
   TEEC_Session sess;
   TEEC_UUID uuid = TA_SEC_KEY_UUID;
   uint32_t err_origin;
   int fd;
   char input[1024];
   char *cmd, *param1, *param2, *param3, *param4;

   argc = argc;
   argv = argv;

   SK_SessionHandle ses_handle;

   // FIFO file path
   char * secfifo = "/data/sec_fifo";
   char * secfifo1 = "/data/sec_fifo1";

   /* Create FIFO to receive command for this app (avoid access+mkfifo TOCTOU) */
   if (mkfifo(secfifo, 0600) == 0) {
      fd = open(secfifo, O_RDONLY);
   } else if (errno == EEXIST) {
      if (mkfifo(secfifo1, 0600) != 0 && errno != EEXIST)
         errx(1, "mkfifo %s failed: %s", secfifo1, strerror(errno));
      fd = open(secfifo1, O_RDONLY);
   } else {
      errx(1, "mkfifo %s failed: %s", secfifo, strerror(errno));
   }
   if (fd < 0)
      errx(1, "open fifo failed: %s", strerror(errno));

   /* Initialize a context connecting us to the TEE */
   res = TEEC_InitializeContext(NULL, &ctx);
   if (res != TEEC_SUCCESS)
      errx(1, "TEEC_InitializeContext failed with code 0x%x", res);

   /*
    * Open a SKS session
    */
   res = TEEC_OpenSession(&ctx, &sess, &uuid,
                          TEEC_LOGIN_PUBLIC, NULL, NULL, &err_origin);
   if (res != TEEC_SUCCESS)
      errx(1, "TEEC_Opensession failed with code 0x%x origin 0x%x",
           res, err_origin);

   while(1){
      int i = 0;
      int more = 0;
      ssize_t nread;

      /* Parse command and the parameters */
      while ((nread = read(fd, input, sizeof(input) - 1)) <= 0) usleep(100000);
      more = (int)nread;
      input[more] = '\0';
      cmd = input;
      while((i < more) && (input[i] != ' ') && (input[i] != '\n')) i++;
      input[i] = 0;
      param1 = (i < more) ? &input[++i] : NULL;
      while((i < more) && (input[i] != ' ') && (input[i] != '\n')) i++;
      input[i] = 0;
      param2 = (i < more) ? &input[++i] : NULL;
      while((i < more) && (input[i] != ' ') && (input[i] != '\n')) i++;
      input[i] = 0;
      param3 = (i < more) ? &input[++i] : NULL;
      while((i < more) && (input[i] != ' ') && (input[i] != '\n')) i++;
      input[i] = 0;
      param4 = (i < more) ? &input[++i] : NULL;
      while((i < more) && (input[i] != ' ') && (input[i] != '\n')) i++;
      input[i] = 0;

      if(1){
        printf("input: >%s<  ", cmd);
        if(param1) printf(">%s<  ", param1);
        if(param2) printf(">%s<  ", param2);
        if(param3) printf(">%s<  ", param3);
        if(param4) printf(">%s<  ", param4);
        printf("\n");
      }

      /* Process the user request */
      switch(atoi(cmd)){
      case 0:
        printf("Bye!!");
        TEEC_CloseSession(&sess);
        TEEC_FinalizeContext(&ctx);
        return 0;

      case 1:
        printf("Invoking TA to create an object \n");
        if (TEEC_SUCCESS == SK_CreateObject (&sess, param1, strlen(param1), &ses_handle)){
           printf ("Success: Created an object\n");
           SK_CloseObject(&ses_handle);
        }
        else
           printf ("Failure: Object not created\n");
        break;

      case 2:
        printf("Invoking TA to look for an object \n");
        if (TEEC_SUCCESS == SK_OpenObject (&sess, param1, strlen(param1), &ses_handle)){
           printf ("Success: Found an object\n");
           SK_CloseObject(&ses_handle);
        }
        else
           printf ("Failure: Object not found\n");
        break;

      case 3:
        printf("Invoking TA to set a public key \n");
        if (TEEC_SUCCESS == SK_OpenObject (&sess, param1, strlen(param1), &ses_handle)) {
           SK_SetPubKey(&ses_handle, test_publ_key, strlen((char*)test_publ_key));
           SK_CloseObject(&ses_handle);
        }
        break;

      case 4:
        printf("Invoking TA to set a digital certificate \n");
        if (TEEC_SUCCESS == SK_OpenObject (&sess, param1, strlen(param1), &ses_handle)) {
           printf("Try setting digital certificate\n");
           SK_SetCertificate(&ses_handle, sample_cert, sizeof(sample_cert));
           SK_CloseObject(&ses_handle);
        }
        break;

      case 5:
        printf("Invoking TA to set private key \n");
        if (TEEC_SUCCESS == SK_OpenObject (&sess, param1, strlen(param1), &ses_handle)) {
           SK_SetPrivKey(&ses_handle, test_priv_key, strlen((char*)test_priv_key), NULL, 0);
           SK_CloseObject(&ses_handle);
        }
        break;

      case 6:
        printf("Invoking TA to generate private key \n");
        if (TEEC_SUCCESS == SK_OpenObject (&sess, param1, strlen(param1), &ses_handle)) {
           SK_GenerateKey(&ses_handle, atoi(param2));
           SK_CloseObject(&ses_handle);
           printf("Success in generating private key\n");
        }
        else {
           printf("Failed: in generating private key\n");
        }
        break;

      case 7:
        printf("Invoking TA to do encryption\n");
        if (TEEC_SUCCESS == SK_OpenObject (&sess, param1, strlen(param1), &ses_handle)) {
           FILE *fpr = NULL, *fpw = NULL;
           uint8_t plain_text[64];
           uint8_t crypt_text[512];
           uint32_t out_len;
	   uint32_t data_len = 0;

           fpr = fopen(param2, "r");
           fpw = fopen(param3, "w");

           if (!(fpw && fpr)){
              printf ("Error accessing files %s %s\n", param2, param3);
              SK_CloseObject(&ses_handle);
              if(fpr) fclose(fpr);
              if(fpw) fclose(fpw);
              return 0;
           }

	   if (param4)
	      data_len = atoi(param4);

	   iv_len = sizeof(iv);
           SK_CryptoInit(&ses_handle, SK_AES_CTR, SK_MODE_ENCRYPT, data_len, iv, &iv_len);

           while((out_len = fread(plain_text, 1, 64, fpr)) == 64) {
             SK_CryptoUpdate(&ses_handle, plain_text, sizeof(plain_text), crypt_text, &out_len);
             fwrite(crypt_text, 1, out_len, fpw);
           }
	   data_len = sizeof(crypt_text);
           SK_CryptoFinal(&ses_handle, plain_text, out_len, crypt_text, &data_len);
           fwrite(crypt_text, 1, data_len, fpw);

           fclose(fpr);
           fclose(fpw);
           SK_CloseObject(&ses_handle);
        }
        break;

      case 8:
        printf("Invoking TA to do decryption\n");
        if (TEEC_SUCCESS == SK_OpenObject (&sess, param1, strlen(param1), &ses_handle)) {
	   FILE *fpr = NULL, *fpw = NULL;
           uint8_t plain_text[512];
           uint8_t crypt_text[64];
           uint32_t out_len;
	   uint32_t data_len = 0;

           fpr = fopen(param2, "r");
           fpw = fopen(param3, "w");

           if (!(fpw && fpr)){
              printf ("Error accessing files %s %s\n", param1, param2);
              SK_CloseObject(&ses_handle);
              if(fpr) fclose(fpr);
              if(fpw) fclose(fpw);
              return 0;
           }

	   if (param4)
	      data_len = atoi(param4);

	   iv_len = sizeof(iv);
           SK_CryptoInit(&ses_handle, SK_AES_CTR, SK_MODE_DECRYPT, data_len, iv, &iv_len);

           while((out_len = fread(crypt_text, 1, 64, fpr)) == 64) {
              SK_CryptoUpdate(&ses_handle, crypt_text, sizeof(crypt_text), plain_text, &out_len);
	      fwrite(plain_text, 1, out_len, fpw);
           }
	   data_len = sizeof(plain_text);
           SK_CryptoFinal(&ses_handle, crypt_text, out_len, plain_text, &data_len);
           fwrite(plain_text, 1, data_len, fpw);

           fclose(fpr);
           fclose(fpw);
           SK_CloseObject(&ses_handle);
        }
        break;

      case 9:
        printf("Invoking TA to do asymmetric encryption\n");
        if (TEEC_SUCCESS == SK_OpenObject (&sess, param1, strlen(param1), &ses_handle)) {
           FILE *fpr = NULL, *fpw = NULL;
           uint8_t plain_text[1024];
           uint8_t crypt_text[1024];
           uint32_t out_len;
	   uint32_t block_size = RSA_KEY_SIZE / 8;

           fpr = fopen(param2, "r");
           fpw = fopen(param3, "w");

           if (!(fpw && fpr)){
              printf ("Error accessing files %s %s\n", param2, param3);
              SK_CloseObject(&ses_handle);
              if(fpr) fclose(fpr);
              if(fpw) fclose(fpw);
              return 0;
           }

           SK_CryptoInit(&ses_handle, SK_RSA, SK_MODE_ENCRYPT, 0, NULL, 0);

	   if(fread(plain_text, 1, block_size, fpr) == block_size) {
	      out_len = sizeof(crypt_text);
	      memset(crypt_text, 0, out_len);
	      if ((TEEC_SUCCESS == SK_CryptoUpdate(&ses_handle, plain_text, block_size, crypt_text, &out_len)) && (out_len == block_size)) {
		 fwrite(crypt_text, 1, block_size, fpw);
		 out_len = 0;
		 SK_CryptoFinal(&ses_handle, NULL, 0, NULL, &out_len);
	      }
	      else {
		 printf ("Error SK_CryptoUpdate to encrypt.\nTry a input where first byte is zero.\n");
	      }
           }
	   else
	     printf("Error insufficient data\n");

           fclose(fpr);
           fclose(fpw);
           SK_CloseObject(&ses_handle);
        }
        break;

      case 10:
        printf("Invoking TA to do asymmetric decryption\n");
        if (TEEC_SUCCESS == SK_OpenObject (&sess, param1, strlen(param1), &ses_handle)) {
           FILE *fpr = NULL, *fpw = NULL;
           uint8_t plain_text[1024];
           uint8_t crypt_text[1024];
           uint32_t out_len;
	   uint32_t block_size = RSA_KEY_SIZE / 8;

           fpr = fopen(param2, "r");
           fpw = fopen(param3, "w");

           if (!(fpw && fpr)){
              printf ("Error accessing files %s %s\n", param2, param3);
              SK_CloseObject(&ses_handle);
              if(fpr) fclose(fpr);
              if(fpw) fclose(fpw);
              return 0;
           }

	   if (TEEC_SUCCESS != SK_CryptoInit(&ses_handle, SK_RSA, SK_MODE_DECRYPT, 0, NULL, 0))
	      printf ("Error  SK_CryptoInit\n");

           if(fread(plain_text, 1, block_size, fpr) == block_size) {
	     out_len = sizeof(crypt_text);
	     memset(crypt_text, 0, out_len);
             if ((TEEC_SUCCESS == SK_CryptoUpdate(&ses_handle, plain_text, block_size, crypt_text, &out_len))) {
	       fwrite(crypt_text, 1, out_len, fpw);
	       out_len = 0;
	       SK_CryptoFinal(&ses_handle, NULL, 0, NULL, &out_len);
	     }
	     else
	       printf ("Error SK_CryptoUpdate to decrypt\nTry a input where first byte is zero.\n");
           }
	   else
	     printf("Error insufficient data\n");

           fclose(fpr);
           fclose(fpw);
           SK_CloseObject(&ses_handle);
        }
        break;

      case 11:
        printf("Invoking TA to do asymmetric sign\n");
        if (TEEC_SUCCESS == SK_OpenObject (&sess, param1, strlen(param1), &ses_handle)) {
           FILE *fpr = NULL, *fpw = NULL;
           uint8_t plain_text[32];
           uint8_t crypt_text[128];
           uint32_t out_len;

           fpr = fopen(param2, "r");
           fpw = fopen(param3, "w");

           if (!(fpw && fpr)) {
              printf ("Error accessing files %s %s\n", param2, param3);
              SK_CloseObject(&ses_handle);
              if(fpr) fclose(fpr);
              if(fpw) fclose(fpw);
              return 0;
           }

           SK_CryptoInit(&ses_handle, SK_RSA_SHA256, SK_MODE_SIGN, 0, NULL, 0);

           if ((out_len = fread(plain_text, 1, 32, fpr)) == 32) {
             unsigned long want_len;
             char *endp;

             errno = 0;
             want_len = strtoul(param4, &endp, 10);
             if (endp == param4 || *endp != '\0' || errno == ERANGE ||
                 want_len < 1UL || want_len > sizeof(crypt_text)) {
                printf("Error: invalid signature output length\n");
             } else {
                out_len = (uint32_t)want_len;
                SK_CryptoSign(&ses_handle, plain_text, sizeof(plain_text), crypt_text, &out_len);
                fwrite(crypt_text, 1, out_len, fpw);
             }
           }

           fclose(fpr);
           fclose(fpw);
           SK_CloseObject(&ses_handle);
        }
        break;

      case 12:
        printf("Invoking TA to do asymmetric verify\n");
        if (TEEC_SUCCESS == SK_OpenObject (&sess, param1, strlen(param1), &ses_handle)) {
           FILE *fpr = NULL, *fpw = NULL;
           uint8_t plain_text[32];
           uint8_t sign_text[128];
           uint32_t sign_len;
           uint32_t match;
           unsigned long want_len;
           char *endp;

           fpr = fopen(param2, "r");
           fpw = fopen(param3, "r");

           if (!(fpw && fpr)){
              printf ("Error accessing files %s %s\n", param2, param3);
              SK_CloseObject(&ses_handle);
              if(fpr) fclose(fpr);
              if(fpw) fclose(fpw);
              return 0;
           }

           SK_CryptoInit(&ses_handle, SK_RSA_SHA256, SK_MODE_VERIFY, 0, NULL, 0);

           errno = 0;
           want_len = strtoul(param4, &endp, 10);
           if (endp == param4 || *endp != '\0' || errno == ERANGE ||
               want_len < 1UL || want_len > sizeof(sign_text)) {
              printf("Error: invalid signature length\n");
           } else {
              sign_len = (uint32_t)want_len;
              if ((fread(plain_text, 1, 32, fpr)) == 32) {
                if ((fread(sign_text, 1, sign_len, fpw)) == sign_len) {
                   SK_CryptoVerify(&ses_handle, plain_text, sizeof(plain_text), sign_text, sign_len, &match);
                   if (match)
                     printf("Signature Matched!!\n");
                   else
                     printf("Signature FAILED\n");
                }
              }
           }

           fclose(fpr);
           fclose(fpw);
           SK_CloseObject(&ses_handle);
        }
        break;

      case 20:
        printf("Invoking TA to generate rsa key pair\n");
        if (TEEC_SUCCESS == SK_OpenObject (&sess, param1, strlen(param1), &ses_handle)) {
	   if (TEEC_SUCCESS == SK_GenerateKeyPair(&ses_handle, SK_RSA_KEY, atoi(param2)))
	      SK_CloseObject(&ses_handle);
	   else
	      printf("Error in generating rsa key pair\n");
	} else {
	   printf("Error in opening rsa key object\n");
	}
	break;
      }
   }

   return 0;
}


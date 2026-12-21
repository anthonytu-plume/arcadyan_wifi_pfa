
// <:copyright-BRCM:2022:proprietary:standard
//
//    Copyright (c) 2022 Broadcom
//    All Rights Reserved
//
//  This program is the proprietary software of Broadcom and/or its
//  licensors, and may only be used, duplicated, modified or distributed pursuant
//  to the terms and conditions of a separate, written license agreement executed
//  between you and Broadcom (an "Authorized License").  Except as set forth in
//  an Authorized License, Broadcom grants no license (express or implied), right
//  to use, or waiver of any kind with respect to the Software, and Broadcom
//  expressly reserves all rights in and to the Software and all intellectual
//  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
//  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
//  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
//
//  Except as expressly set forth in the Authorized License,
//
//  1. This program, including its structure, sequence and organization,
//     constitutes the valuable trade secrets of Broadcom, and you shall use
//     all reasonable efforts to protect the confidentiality thereof, and to
//     use this information only in connection with your use of Broadcom
//     integrated circuit products.
//
//  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
//     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
//     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
//     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
//     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
//     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
//     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
//     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
//     PERFORMANCE OF THE SOFTWARE.
//
//  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
//     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
//     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
//     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
//     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
//     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
//     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
//     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
//     LIMITED REMEDY.
// :>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <termios.h>
#include <ctype.h>
#include <openssl/evp.h>
#include <openssl/kdf.h>
#include <openssl/params.h>
#include <openssl/core_names.h>
#include <openssl/crypto.h>

// pw_wrap can be called with the same arguments as /bin/sh
// and will either challenge for a password before exec-ing /bin/sh
// with the same arguments or skip the password challenge.
// The password challenge is enabled by the u-boot environemnt
// variables pwwrap_pw and pwwrap_prompt
// Typically, a u-boot lockdown program will generate the password
// using a hash of an exported secret key and a portion of the device serial
// number.  The prompt would typically show the device serial number
// and then expect the password to be returned
//
// an example of a way to generate the Argon2id hex digest offline (OpenSSL 3.2+):
// openssl kdf -keylen 32 -kdfopt pass:saltYES -kdfopt salt:pw_wrap_v1 -kdfopt iter:3 -kdfopt threads:1 -kdfopt lanes:1 -kdfopt memcost:65536 ARGON2ID
//
// which returns 32 raw bytes (formatted as 64-char lowercase hex):
// setenv pwwrap_pw salt:<argon2id-hex-digest>
// or with explicit v2 version prefix:
// setenv pwwrap_pw v2:salt:<argon2id-hex-digest>
// setenv pwwrap_prompt type YES
//
// Note: Legacy single-round SHA-256 digests (salt:sha256hex) are also verified
// via in-memory fallback for backward compatibility with existing provisioned units.
//


#define PWPASS "/proc/environment/pwwrap_pw"
#define PWPROMPT "/proc/environment/pwwrap_prompt"

/* Use this variable to remember original terminal attributes. */
static struct termios saved_attributes;

static void
reset_input_mode (void)
{
  tcsetattr (STDIN_FILENO, TCSANOW, &saved_attributes);
}

static void
set_input_mode (void)
{
  struct termios tattr;

  /* Make sure stdin is a terminal. */
  if (!isatty (STDIN_FILENO))
    {
      fprintf (stderr, "Not a terminal.\n");
      exit (EXIT_FAILURE);
    }

  /* Save the terminal attributes so we can restore them later. */
  tcgetattr (STDIN_FILENO, &saved_attributes);
  atexit (reset_input_mode);

  /* Set the funny terminal modes. */
  tcgetattr (STDIN_FILENO, &tattr);
  tattr.c_lflag &= ~(ICANON | ECHO);	/* Clear ICANON and ECHO. */
  tattr.c_cc[VMIN] = 1;
  tattr.c_cc[VTIME] = 0;
  tcsetattr (STDIN_FILENO, TCSAFLUSH, &tattr);
}

static int
compute_argon2id_hex (const char *pwd, char *hex_out, size_t hex_out_size)
{
  EVP_KDF *kdf = NULL;
  EVP_KDF_CTX *kctx = NULL;
  unsigned char out[32];
  uint32_t iter = 3;
  uint32_t threads = 1;
  uint32_t lanes = 1;
  uint32_t memcost = 65536; /* 2^16 KiB = 64 MiB */
  /* Fixed domain-separation pepper ("pw_wrap_v1"). Uniqueness across devices
   * relies on the per-device salt stored in PWPASS being prepended into the
   * candidate password material (salt || user_input). */
  const char *pepper = "pw_wrap_v1";
  OSSL_PARAM params[8], *p = params;
  int ret = -1;

  kdf = EVP_KDF_fetch (NULL, "ARGON2ID", NULL);
  if (!kdf)
  {
    return -1;
  }

  kctx = EVP_KDF_CTX_new (kdf);
  EVP_KDF_free (kdf);
  if (!kctx)
  {
    return -1;
  }

  *p++ = OSSL_PARAM_construct_octet_string (OSSL_KDF_PARAM_PASSWORD, (void *)pwd, strlen (pwd));
  *p++ = OSSL_PARAM_construct_octet_string (OSSL_KDF_PARAM_SALT, (void *)pepper, strlen (pepper));
  *p++ = OSSL_PARAM_construct_uint32 (OSSL_KDF_PARAM_ITER, &iter);
  *p++ = OSSL_PARAM_construct_uint32 (OSSL_KDF_PARAM_THREADS, &threads);
  *p++ = OSSL_PARAM_construct_uint32 (OSSL_KDF_PARAM_ARGON2_LANES, &lanes);
  *p++ = OSSL_PARAM_construct_uint32 (OSSL_KDF_PARAM_ARGON2_MEMCOST, &memcost);
  *p = OSSL_PARAM_construct_end ();

  if (EVP_KDF_derive (kctx, out, sizeof (out), params) == 1)
  {
    if (hex_out_size >= sizeof (out) * 2 + 1)
    {
      size_t j;
      for (j = 0; j < sizeof (out); j++)
      {
        snprintf (hex_out + (j * 2), hex_out_size - (j * 2), "%02x", out[j]);
      }
      hex_out[sizeof (out) * 2] = '\0';
      ret = 0;
    }
  }

  OPENSSL_cleanse (out, sizeof (out));
  EVP_KDF_CTX_free (kctx);
  return ret;
}

static int
compute_sha256_hex (const char *pwd, char *hex_out, size_t hex_out_size)
{
  unsigned char hash[32];
  size_t md_len = 0;
  size_t j;

  if (hex_out_size < sizeof (hash) * 2 + 1)
  {
    return -1;
  }

  if (EVP_Q_digest (NULL, "SHA256", NULL, pwd, strlen (pwd), hash, &md_len) != 1 || md_len != sizeof (hash))
  {
    OPENSSL_cleanse (hash, sizeof (hash));
    return -1;
  }

  for (j = 0; j < sizeof (hash); j++)
  {
    snprintf (hex_out + (j * 2), hex_out_size - (j * 2), "%02x", hash[j]);
  }
  hex_out[sizeof (hash) * 2] = '\0';

  OPENSSL_cleanse (hash, sizeof (hash));
  return 0;
}

int
main (int argc, char **argv)
{
  int i = 0;
  int ok = 0;
  char c, password[100], asterisk = '*';
  char *newarg[32];
  char prompt[128];
  FILE *pwf;
  char *sha;
  char pwbuf[128];
  char pwsha[100];

  tcgetattr (STDIN_FILENO, &saved_attributes);
  if ((pwf = fopen (PWPASS, "r")) == 0)
  {
    ok = 1;
  }
  else
  {
    char *saveptr = NULL;
    const char *token1 = NULL;
    char *token2 = NULL, *token3 = NULL;
    int is_v2 = 0;

    if (fscanf (pwf, "%127s", pwbuf) != 1)
    {
      fclose (pwf);
      goto fail;
    }
    fclose (pwf);

    token1 = strtok_r (pwbuf, ":", &saveptr);
    token2 = strtok_r (NULL, ":", &saveptr);
    token3 = strtok_r (NULL, ":", &saveptr);

    if (token3 != NULL)
    {
      /* Format: v2:salt:hash */
      if (strcmp (token1, "v2") == 0)
      {
        strncpy (password, token2, sizeof (password) - 1);
        password[sizeof (password) - 1] = '\0';
        sha = token3;
        is_v2 = 1;
      }
      else
      {
        goto fail;
      }
    }
    else if (token2 != NULL)
    {
      /* Format: salt:hash (legacy unversioned) */
      strncpy (password, token1, sizeof (password) - 1);
      password[sizeof (password) - 1] = '\0';
      sha = token2;
      is_v2 = 0;
    }
    else
    {
      goto fail;
    }

    if (0 != (pwf = fopen (PWPROMPT, "r")))
    {
      fgets (prompt, sizeof (prompt) - 1, pwf);
      prompt[sizeof (prompt) - 1] = '\0';
      fclose (pwf);
      write (STDOUT_FILENO, prompt, strlen (prompt));
    }
    set_input_mode ();
    i = strlen (password);
    while (read (STDIN_FILENO, &c, 1) && (isalnum (c) || ispunct (c))
      && (size_t)i < sizeof (password) - 2)
    {
      password[i++] = c;
      write (STDOUT_FILENO, &asterisk, 1);
    }

    password[i] = 0;

    if (compute_argon2id_hex (password, pwsha, sizeof (pwsha)) == 0
        && strcasecmp (sha, pwsha) == 0)
    {
      ok = 1;
      printf ("ok\n");
    }
    else if (!is_v2 && compute_sha256_hex (password, pwsha, sizeof (pwsha)) == 0
             && strcasecmp (sha, pwsha) == 0)
    {
      /* Backward-compatible fallback for legacy SHA-256 provisioned units */
      ok = 1;
      printf ("ok\n");
    }
    else
    {
      ok = 0;
      printf ("rejected\n");
    }

    OPENSSL_cleanse (password, sizeof (password));
    OPENSSL_cleanse (pwbuf, sizeof (pwbuf));
    OPENSSL_cleanse (pwsha, sizeof (pwsha));
  }
  reset_input_mode ();
  if (ok)
  {
    for (i = 0; i <= argc && (size_t)i < sizeof (newarg) / sizeof (newarg[0]) - 1; i++)
    {
      newarg[i] = argv[i];
    }
    newarg[i] = NULL;
    newarg[0] = "/bin/sh";
    execv ("/bin/sh", newarg);
  }
fail:
  OPENSSL_cleanse (password, sizeof (password));
  OPENSSL_cleanse (pwbuf, sizeof (pwbuf));
  OPENSSL_cleanse (pwsha, sizeof (pwsha));
  printf ("failed\n");
  return 1;
}

/*
 * usp_pa_vendor_plume.c
 *
 * Plume vendor plugin for obuspa, loaded at startup with the
 * --plugin (-x) option, e.g:
 *
 *   obuspa --plugin /usr/libexec/usp-pa-vendor-rdk.so \
 *          --plugin /usr/libexec/usp-pa-vendor-plume.so ...
 *
 * It implements the get_trust_store_cb vendor hook, loading CA
 * certificates listed in the following environment variables into
 * obuspa's trust store. If a CA bundle is also given with the
 * -t/--truststore option, these certificates are added on top of it:
 *
 *   TrustStoreURI           - CAs installed with ROLE_TRUST_STORE_DEFAULT
 *   TrustStoreRestrictedURI - CAs installed with ROLE_UNTRUSTED, so
 *                             controllers presenting a certificate chain
 *                             anchored to these CAs are granted the
 *                             Untrusted role instead of full access
 *
 * Both environment variables accept a comma separated list of PEM files,
 * each entry optionally using the file:// scheme (RFC8089). A comma is
 * used as the delimiter because the conventional colon of PATH-style
 * lists would clash with the file:// scheme. Leading whitespace around
 * entries is ignored and empty entries are skipped. Files that cannot
 * be opened are logged and skipped, without affecting the remaining
 * entries.
 *
 * It also implements the get_agent_cert_cb vendor hook, loading the
 * client (agent) certificate and private key used to authenticate this
 * device:
 *
 *   CertificateURI - PEM file containing the client certificate
 *   PrivateKeyURI  - PEM file containing the client private key
 *
 * Both accept a single file path, optionally using the file:// scheme.
 * NOTE: the -a/--authcert command line option takes precedence over this
 * hook in obuspa; the hook is only consulted when -a is not given (or is
 * given as "null").
 *
 * Each hook is only registered when its environment variable(s) are set,
 * otherwise obuspa's behaviour is unchanged.
 *
 * This is a port of the prplOS obuspa patches
 * 011-load_agent_trust_store_cb.patch and
 * 012-load_agent_trust_store_restricted_cb.patch (CORE-2502/CORE-2503),
 * packaged as a standalone plugin because the RDK-B usp-pa vendor layer
 * does not carry these patches.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <openssl/err.h>
#include <openssl/evp.h>
#include <openssl/pem.h>
#include <openssl/x509.h>

#include "usp_err_codes.h"
#include "vendor_defs.h"
#include "vendor_api.h"
#include "usp_api.h"
#include "usp_mem.h"

#define TRUST_STORE_URI_ENV             "TrustStoreURI"
#define TRUST_STORE_RESTRICTED_URI_ENV  "TrustStoreRestrictedURI"
#define CERTIFICATE_URI_ENV             "CertificateURI"
#define PRIVATE_KEY_URI_ENV             "PrivateKeyURI"

// Strip the scheme, if a URI is specified as a file URI (RFC8089)
static const char *strip_file_scheme(const char *uri)
{
    if (uri == NULL)
    {
        return NULL;
    }

    if (strncmp(uri, "file://", 7) == 0)
    {
        uri += 7;
    }

    return uri;
}

static void load_trust_store_file(trust_store_t **trusted_certs, int *num_certs, const char *truststore_uri, int role_instance)
{
    FILE *fp;
    X509 *cert;
    unsigned char *der;
    unsigned char *p;
    int der_len;
    trust_store_t *ct;
    int count = 0;

    // Strip the scheme, if the trust store is specified as a file URI (RFC8089)
    truststore_uri = strip_file_scheme(truststore_uri);

    // Exit if unable to open the file containing the CA certs in PEM format
    fp = fopen(truststore_uri, "r");
    if (fp == NULL)
    {
        USP_LOG_Warning("%s: Failed to open trust store file %s", __FUNCTION__, truststore_uri);
        return;
    }

    // Iterate over all PEM certs in the file, converting each to the DER format required by the caller
    while ((cert = PEM_read_X509(fp, NULL, NULL, NULL)) != NULL)
    {
        // Determine the size of the DER form, then let i2d_X509() write it into a USP allocated buffer,
        // so that cert_data ownership stays with the USP memory helpers (avoiding cross-allocator issues)
        der_len = i2d_X509(cert, NULL);
        if (der_len <= 0)
        {
            USP_LOG_Warning("%s: i2d_X509() failed for a cert in %s. Skipping it", __FUNCTION__, truststore_uri);
            X509_free(cert);
            continue;
        }

        der = USP_MALLOC(der_len);
        p = der;    // i2d_X509() advances the pointer it is given, so use a copy
        der_len = i2d_X509(cert, &p);
        X509_free(cert);
        if (der_len <= 0)
        {
            USP_LOG_Warning("%s: i2d_X509() failed for a cert in %s. Skipping it", __FUNCTION__, truststore_uri);
            USP_FREE(der);
            continue;
        }

        // NOTE: cert_data must remain allocated, as the caller references it after this function returns
        *trusted_certs = USP_REALLOC(*trusted_certs, (*num_certs+1)*sizeof(trust_store_t));
        ct = &(*trusted_certs)[(*num_certs)++];
        ct->cert_data = der;
        ct->cert_len = der_len;
        ct->role_instance = role_instance;
        count++;
    }

    // Clear the expected no-start-line error pushed by PEM_read_X509() at end-of-file,
    // so it cannot confuse later OpenSSL operations in this process
    ERR_clear_error();
    fclose(fp);

    USP_LOG_Info("%s: Loaded %d trust store cert(s) from %s (role_instance=%d)", __FUNCTION__, count, truststore_uri, role_instance);
}

static void load_trust_store_list(trust_store_t **trusted_certs, int *num_certs, const char *uri_list, int role_instance)
{
    char *list_copy;
    char *uri;
    char *saveptr = NULL;

    // Exit if the list of trust store URIs is not set
    if (uri_list == NULL || uri_list[0] == '\0')
    {
        return;
    }

    // Iterate over the comma separated list of trust store URIs, loading the certs from each file
    list_copy = USP_STRDUP((char *)uri_list);
    for (uri = strtok_r(list_copy, ",", &saveptr); uri != NULL; uri = strtok_r(NULL, ",", &saveptr))
    {
        // Skip leading whitespace, then skip the entry if it is empty
        while (*uri == ' ')
        {
            uri++;
        }
        if (*uri == '\0')
        {
            continue;
        }

        load_trust_store_file(trusted_certs, num_certs, uri, role_instance);
    }
    USP_FREE(list_copy);
}

static const trust_store_t *load_trust_store(int *num_trusted_certs)
{
    static trust_store_t *trusted_certs = NULL;
    static int num_certs = 0;
    static const trust_store_t empty_trust_store = {0};  // Returned on failure, as the caller treats NULL as an error

    // Exit if the certs have already been loaded, returning the cached results
    if (trusted_certs != NULL)
    {
        *num_trusted_certs = num_certs;
        return trusted_certs;
    }

    load_trust_store_list(&trusted_certs, &num_certs, getenv(TRUST_STORE_URI_ENV), ROLE_TRUST_STORE_DEFAULT);
    load_trust_store_list(&trusted_certs, &num_certs, getenv(TRUST_STORE_RESTRICTED_URI_ENV), ROLE_UNTRUSTED);

    *num_trusted_certs = num_certs;
    return (trusted_certs != NULL) ? trusted_certs : &empty_trust_store;
}

// Load the first PEM certificate from the given file, returning its DER form in a USP allocated buffer
static int load_agent_cert_file(const char *cert_uri, unsigned char **der, int *der_len)
{
    FILE *fp;
    X509 *cert;
    unsigned char *p;
    int len;

    cert_uri = strip_file_scheme(cert_uri);

    // Exit if the certificate URI is not set (e.g. env var cleared after registration)
    if (cert_uri == NULL || cert_uri[0] == '\0')
    {
        USP_LOG_Warning("%s: Client certificate URI is not set", __FUNCTION__);
        return USP_ERR_INTERNAL_ERROR;
    }

    // Exit if unable to open the file containing the client cert in PEM format
    fp = fopen(cert_uri, "r");
    if (fp == NULL)
    {
        USP_LOG_Warning("%s: Failed to open client certificate file %s", __FUNCTION__, cert_uri);
        return USP_ERR_INTERNAL_ERROR;
    }

    cert = PEM_read_X509(fp, NULL, NULL, NULL);
    fclose(fp);
    if (cert == NULL)
    {
        USP_LOG_Warning("%s: No PEM certificate found in %s", __FUNCTION__, cert_uri);
        return USP_ERR_INTERNAL_ERROR;
    }

    // Determine the size of the DER form, then let i2d_X509() write it into a USP allocated buffer,
    // so that cert_data ownership stays with the USP memory helpers (avoiding cross-allocator issues)
    len = i2d_X509(cert, NULL);
    if (len <= 0)
    {
        USP_LOG_Warning("%s: i2d_X509() failed for %s", __FUNCTION__, cert_uri);
        X509_free(cert);
        return USP_ERR_INTERNAL_ERROR;
    }

    *der = USP_MALLOC(len);
    p = *der;    // i2d_X509() advances the pointer it is given, so use a copy
    len = i2d_X509(cert, &p);
    X509_free(cert);
    if (len <= 0)
    {
        USP_LOG_Warning("%s: i2d_X509() failed for %s", __FUNCTION__, cert_uri);
        USP_FREE(*der);
        *der = NULL;
        return USP_ERR_INTERNAL_ERROR;
    }

    *der_len = len;
    return USP_ERR_OK;
}

// Load the PEM private key from the given file, returning its DER form in a USP allocated buffer
static int load_agent_key_file(const char *key_uri, unsigned char **der, int *der_len)
{
    FILE *fp;
    EVP_PKEY *pkey;
    unsigned char *p;
    int len;

    key_uri = strip_file_scheme(key_uri);

    // Exit if the private key URI is not set (e.g. env var cleared after registration)
    if (key_uri == NULL || key_uri[0] == '\0')
    {
        USP_LOG_Warning("%s: Private key URI is not set", __FUNCTION__);
        return USP_ERR_INTERNAL_ERROR;
    }

    // Exit if unable to open the file containing the private key in PEM format
    fp = fopen(key_uri, "r");
    if (fp == NULL)
    {
        USP_LOG_Warning("%s: Failed to open private key file %s", __FUNCTION__, key_uri);
        return USP_ERR_INTERNAL_ERROR;
    }

    pkey = PEM_read_PrivateKey(fp, NULL, NULL, NULL);
    fclose(fp);
    if (pkey == NULL)
    {
        USP_LOG_Warning("%s: No PEM private key found in %s", __FUNCTION__, key_uri);
        return USP_ERR_INTERNAL_ERROR;
    }

    // Convert to the DER form expected by obuspa's d2i_AutoPrivateKey()
    len = i2d_PrivateKey(pkey, NULL);
    if (len <= 0)
    {
        USP_LOG_Warning("%s: i2d_PrivateKey() failed for %s", __FUNCTION__, key_uri);
        EVP_PKEY_free(pkey);
        return USP_ERR_INTERNAL_ERROR;
    }

    *der = USP_MALLOC(len);
    p = *der;    // i2d_PrivateKey() advances the pointer it is given, so use a copy
    len = i2d_PrivateKey(pkey, &p);
    EVP_PKEY_free(pkey);
    if (len <= 0)
    {
        USP_LOG_Warning("%s: i2d_PrivateKey() failed for %s", __FUNCTION__, key_uri);
        USP_FREE(*der);
        *der = NULL;
        return USP_ERR_INTERNAL_ERROR;
    }

    *der_len = len;
    return USP_ERR_OK;
}

static int load_agent_cert(agent_cert_info_t *info)
{
    static agent_cert_info_t cached_info = {0};
    int err;

    // Exit if the cert and key have already been loaded, returning the cached results
    // NOTE: the buffers must remain allocated, as the caller references them after this function returns
    if (cached_info.cert_data != NULL)
    {
        *info = cached_info;
        return USP_ERR_OK;
    }

    err = load_agent_cert_file(getenv(CERTIFICATE_URI_ENV), &cached_info.cert_data, &cached_info.cert_len);
    if (err != USP_ERR_OK)
    {
        // Returning an empty info structure is handled gracefully by obuspa:
        // no client cert is presented, matching the behaviour when the files are absent
        return USP_ERR_OK;
    }

    err = load_agent_key_file(getenv(PRIVATE_KEY_URI_ENV), &cached_info.key_data, &cached_info.key_len);
    if (err != USP_ERR_OK)
    {
        USP_FREE(cached_info.cert_data);
        memset(&cached_info, 0, sizeof(cached_info));
        return USP_ERR_OK;
    }

    USP_LOG_Info("%s: Loaded client certificate from %s and private key from %s",
                 __FUNCTION__, getenv(CERTIFICATE_URI_ENV), getenv(PRIVATE_KEY_URI_ENV));
    *info = cached_info;
    return USP_ERR_OK;
}

/*********************************************************************//**
**
** VENDOR_Init
**
** Plugin entry point called by obuspa's PLUGIN_Init(), after the built-in
** vendor layer's VENDOR_Init(). Callbacks registered here override any
** non-NULL callback registered earlier (USP_REGISTER_CoreVendorHooks
** merges non-NULL entries).
**
** \return  USP_ERR_OK if successful
**
**************************************************************************/
int VENDOR_Init(void)
{
    vendor_hook_cb_t callbacks;
    const char *truststore_uri = getenv(TRUST_STORE_URI_ENV);
    const char *truststore_restricted_uri = getenv(TRUST_STORE_RESTRICTED_URI_ENV);
    const char *certificate_uri = getenv(CERTIFICATE_URI_ENV);
    const char *private_key_uri = getenv(PRIVATE_KEY_URI_ENV);

    memset(&callbacks, 0, sizeof(callbacks));

    if ((truststore_uri != NULL && truststore_uri[0] != '\0') ||
        (truststore_restricted_uri != NULL && truststore_restricted_uri[0] != '\0'))
    {
        USP_LOG_Info("%s: registering get_trust_store_cb", __FUNCTION__);
        callbacks.get_trust_store_cb = load_trust_store;
    }

    if ((certificate_uri != NULL && certificate_uri[0] != '\0') &&
        (private_key_uri != NULL && private_key_uri[0] != '\0'))
    {
        USP_LOG_Info("%s: registering get_agent_cert_cb", __FUNCTION__);
        callbacks.get_agent_cert_cb = load_agent_cert;
    }

    return USP_REGISTER_CoreVendorHooks(&callbacks);
}

/*********************************************************************//**
**
** VENDOR_Start
**
** Plugin entry point called by obuspa's PLUGIN_Start(). Nothing to do here.
**
** \return  USP_ERR_OK if successful
**
**************************************************************************/
int VENDOR_Start(void)
{
    return USP_ERR_OK;
}

/*********************************************************************//**
**
** VENDOR_Stop
**
** Plugin entry point called by obuspa's PLUGIN_Stop(). Nothing to do here.
**
** \return  USP_ERR_OK if successful
**
**************************************************************************/
int VENDOR_Stop(void)
{
    return USP_ERR_OK;
}

/*
 * UT Wrapper for fcache_fpe.c
 * Provides necessary headers for standalone compilation in UT environment
 */

#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdio.h>

/* UT kernel compatibility layer */
#include "rdpa_net_sim.h"

/* Blog packet header type definitions from BDMF simulation layer */
#include "bdmf_blog_net_sim.h"

/* UT Blog API - provides Blog_t and related types */
#include "pktrunner_blog.h"

/* RDPA simulation layer - provides BCM_HwAccelPrepend_t and other pktrunner types */
#include "pktrunner_rdpa_sim.h"

/* Fcache FPE header - provides fpe_cmd_t, fc_fpe_get_prepend_fn_t, etc */
#include "fcache_fpe.h"

#include "rdpa_blog.h"

/* Blog API functions for UT */
static int blog_is_llc_snap_insert(Blog_t *blog_p)
{
    if ( (blog_p->tx.info.phyHdrType == BLOG_WLANPHY) &&
         ( (!(blog_p)->rnr.is_wfd && (blog_p)->rnr.llcsnap_flag) ||
           ((blog_p)->rnr.is_wfd && (blog_p)->wfd.nic_ucast.is_chain &&
           (blog_p)->wfd.nic_ucast.llcsnap_flag) ) )
    {
        return 1;
    }
    else
    {
        return 0;
    }
}

static int blog_is_llc_snap_length_set(Blog_t *blog_p)
{
    /* XPE and GPE need length update, SPE doesn't need */
    return 1;
}

/* Include the actual fcache_fpe.c implementation */
#include "fcache_fpe.c"


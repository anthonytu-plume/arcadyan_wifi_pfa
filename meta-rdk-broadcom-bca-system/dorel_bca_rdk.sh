#!/bin/bash

#sanitize source

#pack source and auxilary tarball
tar cfz bca_rdk.tar.gz --exclude .git \
        meta-rdk-broadcom-bca-system \
        meta-rdk-broadcom-bca-soc \
        rdkb/components/opensource/ccsp/CcspGPONAgent \
        bcasdk_aux




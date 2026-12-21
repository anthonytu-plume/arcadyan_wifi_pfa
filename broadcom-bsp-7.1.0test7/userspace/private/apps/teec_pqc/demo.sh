#!/bin/bash

# Run the PQC (ML-KEM) TA round-trip test.
#
# Unlike teec_sec_key's demo.sh, teec_pqc is a one-shot self-testing
# program (see teec_pqc.c) - there is no FIFO to feed it commands, it
# just runs GenKey -> Encap -> Decap -> (denied) GetKey once and exits.

killall tee-supplicant 2> /dev/null
sleep 1

/bin/tee-supplicant&
sleep 1

/bin/teec_pqc
status=$?

killall tee-supplicant

exit $status

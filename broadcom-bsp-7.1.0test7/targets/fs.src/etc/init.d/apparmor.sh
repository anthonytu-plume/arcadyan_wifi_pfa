#!/bin/sh

# By default, this script loads every AppArmor profile in /etc/apparmor.d/bcm.
# Review these profiles and enable only the ones matching apps present in your system,
# and for which you want an AppArmor profile enforced.
# For example:
#   apparmor_parser -r /etc/apparmor.d/bcm/bin.bp3

apparmor_parser -r /etc/apparmor.d/bcm/*

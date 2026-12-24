#!/bin/sh
# Allow the "plume-fsm" user role in the generic sandbox (ExecEnv.1).
# The sandbox has no default for AvailableUserRoles, so set it after timingila is up.
ROLE="plume-fsm"
EE="Device.SoftwareModules.ExecEnv.1"
i=0
while [ $i -lt 90 ]; do
    cur=$(ba-cli "${EE}.AvailableUserRoles?" 2>/dev/null)
    case "$cur" in
        *AvailableUserRoles=*) break ;;
    esac
    i=$((i+1)); sleep 2
done
case "$cur" in
    *AvailableUserRoles=*) ;;
    *) echo "lcm-fsm-role: ${EE} not available" >&2; exit 1 ;;
esac
case "$cur" in
    *"$ROLE"*) echo "lcm-fsm-role: already allowed"; exit 0 ;;
esac
ba-cli "${EE}.ModifyAvailableRoles(AvailableRoles=\"\", AvailableUserRoles=\"${ROLE}\")" || exit 1
echo "lcm-fsm-role: allowed ${ROLE}"

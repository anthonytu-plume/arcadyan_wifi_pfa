#!/bin/sh
# Mount an overlay on /etc (upper layer on the writable /data partition) and
# keep every mount that already exists below /etc (tmpfs /etc/config, bind
# mounted files such as /etc/hosts, ...): a plain overlay on /etc would hide them.
#
# usage: etc-overlay.sh <base-dir>      (upper/ and work/ are created in it)
# env (for tests): ETC_DIR DATA_DIR HOLD_DIR WAIT_SECS

BASE="${1:-/data/ovl/etc}"
ETC="${ETC_DIR:-/etc}"
DATA="${DATA_DIR:-/data}"
HOLD="${HOLD_DIR:-/run/etc-overlay-hold}"
WAIT="${WAIT_SECS:-120}"

is_mounted() { grep -q " $1 " /proc/mounts; }

# already an overlay on /etc: nothing to do
if grep -q " $ETC overlay " /proc/mounts; then
    echo "etc-overlay: $ETC is already an overlay"
    exit 0
fi

# /data is not a systemd mount unit on this system: wait until it is mounted
n=0
while ! is_mounted "$DATA"; do
    n=$((n + 1))
    if [ "$n" -gt "$WAIT" ]; then
        echo "etc-overlay: $DATA is not mounted after ${WAIT}s" >&2
        exit 1
    fi
    sleep 1
done

mkdir -p "$BASE/upper" "$BASE/work" "$HOLD" || exit 1

# 1. remember the mounts below /etc (bind them into a holding directory)
list=""
i=0
while read -r dev mp rest; do
    case "$mp" in
        "$ETC"/*) ;;
        *) continue ;;
    esac
    i=$((i + 1))
    if [ -d "$mp" ]; then mkdir -p "$HOLD/$i"; else : > "$HOLD/$i"; fi
    if mount --bind "$mp" "$HOLD/$i"; then
        list="$list $i:$mp"
    else
        echo "etc-overlay: could not save $mp" >&2
    fi
done < /proc/mounts

# 2. the overlay
if ! mount -t overlay overlay -o "lowerdir=$ETC,upperdir=$BASE/upper,workdir=$BASE/work" "$ETC"; then
    echo "etc-overlay: overlay mount failed" >&2
    for e in $list; do umount "$HOLD/${e%%:*}" 2>/dev/null; done
    exit 1
fi

# 3. put the saved mounts back
for e in $list; do
    k="${e%%:*}"; mp="${e#*:}"
    if [ -d "$HOLD/$k" ]; then mkdir -p "$mp"; else [ -e "$mp" ] || : > "$mp"; fi
    mount --bind "$HOLD/$k" "$mp" || echo "etc-overlay: could not restore $mp" >&2
    umount "$HOLD/$k" 2>/dev/null
done
echo "etc-overlay: overlay on $ETC (upper $BASE/upper), restored:$list"
exit 0

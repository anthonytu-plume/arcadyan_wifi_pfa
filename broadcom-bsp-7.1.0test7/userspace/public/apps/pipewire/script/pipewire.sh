#!/bin/sh
# /etc/init.d/pipewire — Self-contained Pipewire launcher

PATH=/sbin:/bin:/usr/sbin:/usr/bin

# Metadata
NAME="pipewire"
DESC="Pipewire sound server"
DAEMON="/bin/pipewire"
SCRIPTNAME="/etc/init.d/$NAME"

# Detect architecture
ARCH=$(uname -m)
LIBDIR=$([ "$ARCH" = "aarch64" ] && echo "/lib64" || echo "/lib")

# Pipewire environment variables (local to this process and its children)
export WIREPLUMBER_MODULE_DIR="${LIBDIR}/wireplumber-0.5"
export SPA_DATA_DIR="${LIBDIR}/spa-0.2"
export ACP_PATHS_DIR="${LIBDIR}/spa-0.2/plugins/alsa/mixer/paths"
export ACP_PROFILES_DIR="${LIBDIR}/spa-0.2/plugins/alsa/mixer/profile-sets"
export ALSA_PLUGIN_DIR="${LIBDIR}/alsa-lib"
export GST_PLUGIN_PATH="/usr/lib"
export XDG_CONFIG_HOME="/etc"
export XDG_STATE_HOME="/tmp"

# Choose config file
CONFIG_FILE="/data/pipewire.conf"
[ -e "$CONFIG_FILE" ] || CONFIG_FILE="/etc/pipewire/pipewire.conf"

# Graceful failure handling
set -e

# Service control
case "$1" in
    start)
        echo "Starting $DESC: $NAME"
        "$DAEMON" -c "$CONFIG_FILE" &
        ;;
    stop)
        echo "Stopping $DESC: $NAME"
        killall "$NAME" 2>/dev/null || true
        ;;
    restart)
        "$0" stop
        "$0" start
        ;;
    status)
        pidof "$NAME" >/dev/null && echo "$NAME is running" || echo "$NAME is not running"
        ;;
    *)
        echo "Usage: $SCRIPTNAME {start|stop|restart|status}" >&2
        exit 1
        ;;
esac

exit 0

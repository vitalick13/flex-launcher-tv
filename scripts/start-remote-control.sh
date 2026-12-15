#!/bin/sh
set -eu
CONFIG_DIR="${XDG_CONFIG_HOME:-$HOME/.config}/flex-launcher"
REMOTE_ROOT="/usr/share/flex-launcher/remote"
PID_FILE="$CONFIG_DIR/remote-control.pid"
LOG_FILE="$CONFIG_DIR/remote-control.log"
mkdir -p "$CONFIG_DIR"
chmod 700 "$CONFIG_DIR"

if [ -f "$PID_FILE" ]; then
    PID="$(cat "$PID_FILE" 2>/dev/null || true)"
    case "$PID" in
        ''|*[!0-9]*) rm -f "$PID_FILE" ;;
        *)
            if kill -0 "$PID" 2>/dev/null; then
                # Restart our own older copy after package upgrades so new
                # API and UI code is loaded; never signal an unrelated PID.
                if [ -r "/proc/$PID/cmdline" ] &&
                   tr '\\0' ' ' < "/proc/$PID/cmdline" | grep -Fq "$REMOTE_ROOT/remote_server.py"; then
                    kill "$PID" 2>/dev/null || true
                    sleep 0.2
                else
                    rm -f "$PID_FILE"
                fi
            else
                rm -f "$PID_FILE"
            fi
            ;;
    esac
fi

if [ ! -f "$REMOTE_ROOT/remote_server.py" ] || [ ! -f "$REMOTE_ROOT/index.html" ]; then
    echo "Flex Remote files are missing from $REMOTE_ROOT" >> "$LOG_FILE"
    exit 1
fi

nohup python3 "$REMOTE_ROOT/remote_server.py" \
    --port 8765 \
    --pin-file "$CONFIG_DIR/remote.pin" \
    --web-root "$REMOTE_ROOT" >> "$LOG_FILE" 2>&1 </dev/null &
echo "$!" > "$PID_FILE"
chmod 600 "$PID_FILE"
sleep 0.2
PID="$(cat "$PID_FILE")"
if ! kill -0 "$PID" 2>/dev/null; then
    rm -f "$PID_FILE"
    echo "Flex Remote failed to start; inspect $LOG_FILE" >&2
    exit 1
fi

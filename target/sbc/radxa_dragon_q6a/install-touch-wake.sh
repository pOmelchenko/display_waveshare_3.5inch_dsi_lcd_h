#!/bin/sh
# Install only after booting the 35H profile on the Q6A.
set -eu
cd "$(dirname "$0")"
name=q6a-35h-touch-wake
old=q6a-greeter-touch-wake.service
guard=90-skip-waveshare-35h.conf
units=/etc/systemd/system
dest="$units/$old.d/$guard"

if [ "$(id -u)" != 0 ] || [ ! -d /sys/firmware/devicetree/base/regulator-waveshare-35h ]; then
    echo "Boot the Q6A Waveshare profile first and run with sudo." >&2
    exit 1
fi

# Check the actual sensor and connector before touching either service.
python3 -I -B - "$name.py" <<'PY'
import runpy
import sys
wake = runpy.run_path(sys.argv[1])
print(wake["goodix"](), wake["panel_state"]())
PY
systemd-analyze verify "./$name.service"
if [ -e "$units/$old" ]; then
    if [ -e "$dest" ] || [ -L "$dest" ]; then
        cmp "$guard" "$dest"
    else
        install -D -m 0644 "$guard" "$dest"
    fi
fi
install -D -m 0644 "$name.py" "/usr/local/libexec/$name.py"
install -m 0644 "$name.service" "$units/$name.service"
systemctl daemon-reload
if [ -e "$units/$old" ]; then
    systemctl stop "$old"
fi
systemctl enable "$name.service"
systemctl restart "$name.service"
systemctl show "$name.service" -p ActiveState -p UnitFileState -p StatusText

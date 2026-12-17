# BTT Pi 2 / CB2

Use the universal DSI socket and the RK3566 Armbian image described in
the [board guide](../../../docs/guides/sbc/btt_pi_2.md). Run from this
directory on the board with Python 3 and device-tree-compiler installed.

```sh
sudo python3 -I install.py --check
sudo python3 -I install.py --install
```

Reboot separately. Use `sudo python3 -I install.py --restore` to select
the backed-up settings for the next boot. No Q6A module is required.

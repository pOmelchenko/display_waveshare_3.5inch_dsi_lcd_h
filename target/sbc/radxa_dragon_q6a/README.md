# Radxa Dragon Q6A

Run `sudo python3 install.py` in this directory on the Q6A to create a
separate **Waveshare 35H (33.15 MHz, burst, HFP/HBP LP)** entry for the
running kernel. Select the original entry for recovery. Use `--entry` to
choose a different source entry. The three historical trials are available
with `--sync-event`, `--sync-pulse` and `--burst`.

For optional [GDM tap to wake](../../../docs/guides/sbc/radxa_dragon_q6a.md#tap-to-wake-at-gdm),
run `sudo sh install-touch-wake.sh` after booting the 35H profile.

[Wiring, installation, rollback, measurements and remaining checks](../../../docs/guides/sbc/radxa_dragon_q6a.md)

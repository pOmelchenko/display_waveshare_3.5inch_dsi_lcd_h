# Waveshare 3.5inch DSI LCD (H) display package

Keep installation and diagnostics in the [target package](target/sbc/radxa_dragon_q6a/README.md).
Record the exact board, kernel, adapter, panel, DSI mode and cold or warm
start in the [Q6A guide](docs/guides/sbc/radxa_dragon_q6a.md). Verify visible
output independently of touch events and DRM state. Document recovery.

## Tracking component work

- Check the current default branch, open and closed issues, PRs and hardware
  evidence before planning work. Reuse an existing outcome. For authorized
  changes, track each independent result in this repository with context,
  acceptance, prerequisites, a verification method and a source link. Link
  the issue from the relevant record. Keep questions and local work read-only.
- Use native sub-issues for independent parts and blocking links for required
  inputs. Check for cycles. Keep implementation and test evidence here.
  Applications that use this package manage their own integration and releases.
- Target `main`. Use `Refs #N` for intermediate PRs. Use `Closes #N` only when
  merging satisfies every criterion. After merge, check the linked issue.
  If physical tests remain, keep it open and record the next procedure.
  Distinguish offline checks from measurements on the named fixture. Link
  the exact revision and results before closing. Keep private configurations,
  raw logs and device identifiers out of public records.

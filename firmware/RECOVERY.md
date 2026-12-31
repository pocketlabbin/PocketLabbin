# Recovery guide · simulation only

Keep the original build evidence and settings. Leave hardware disconnected. This rehearsal cannot recover a physical board.

| Observation | Expected behavior and next check |
|---|---|
| Identity, approval or application rejected | Stop. Confirm JAEGER, the active slot, matching reviewed default image and full SHA-256. Never substitute a diagnostic image or regenerate approval from the rejected input. |
| Interrupted copy or copy mismatch | The old slot stays confirmed. A full copy interrupted before pending metadata is also ineligible. Simulate boot, check the original settings and retry only with the approved data. |
| Pending image fails recheck | Boot selects the verified fallback. No trial ticket is issued. |
| Confirmed fallback fails before trial entry or confirmation | The candidate remains unconfirmed. The model enters recovery and preserves settings, including when clean mode was requested. |
| Trial fails or hangs | Confirm with a failed verdict or simulate a reset with a second boot. Verify that the previous slot and settings return. A stale acknowledgement cannot confirm a later trial. |
| Confirmed application becomes corrupt | Boot can use an intact previously confirmed slot if still present. Successful clean confirmation already cleared settings. Fallback does not restore deleted data. |
| No intact confirmed slot | Recovery state reports no running image and rejects staging. Stop. Preserve the failed state for inspection. Only a new trusted baseline can start a fresh simulation. |

Run the [host rehearsal](MANUAL.md#rehearse-an-update) to reproduce these cases. The tests cover both slot directions and every interruption byte of a small synthetic image. Physical reset timing, recovery pins, rollback bootloader configuration, settings migration and power-loss durability remain unverified. No flash or cell connection is authorized.

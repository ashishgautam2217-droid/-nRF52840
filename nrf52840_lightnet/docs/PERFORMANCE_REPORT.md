# Performance Report (Template) — nRF52840 LightNet

## Test Setup
- Hardware: nRF52840 DK (PCA10056) x2
- Firmware: `lightnet_demo`
- Radio:
  - Bitrate: 1 Mbps (default)
  - Tx Power: 0 dBm (default)
  - Channel: selected via scan (range 20–80)
- Environment:
  - Distance between boards: ____ meters
  - Line-of-sight: Yes/No
  - Interference sources (Wi-Fi/BLE/etc.): __________

## Metrics

### Throughput
**Definition:** successful application payload bytes delivered per second (unicast with ACK or broadcast).

**Method:**
- Send N packets of size S at interval T, record successes.
- Throughput = (success_count * S) / total_time

| Mode | Payload Size (bytes) | Packet Interval (ms) | Duration (s) | Success % | Throughput (kbps) |
|------|-----------------------|----------------------|--------------|-----------|-------------------|
| Unicast+ACK | | | | | |
| Broadcast | | | | | |

### Latency
**Definition:** time from sender `send()` to sender receiving ACK (unicast) or receiving echo response (application-level).

**Method (unicast ACK RTT):**
- Sender stamps a counter, calls `send(dst, payload, request_ack=true)`
- Measure elapsed time (instrument with hardware timer or cycle counter)

| Mode | Payload Size (bytes) | Samples | Min (ms) | Avg (ms) | P95 (ms) | Max (ms) |
|------|-----------------------|---------|----------|----------|----------|----------|
| Unicast+ACK | | | | | | |

## Observations
- Channel scan results:
  - best channel chosen: ____
  - average RSSI on best channel: ____ dBm
- CCA threshold used: ____ dBm
- Retries / NoAck rate: ____

## Conclusions
- Achieved throughput: ____
- Typical latency: ____
- Suggested parameter tuning:
  - `cca_rssi_threshold_dbm`: ____
  - `max_retries`: ____
  - `ack_timeout_us`: ____

## Appendix: Firmware configuration
Paste relevant `Config` values used:

```txt
self_addr=...
channel=...
tx_power_dbm=...
bitrate=...
max_retries=...
ack_timeout_us=...
cca_rssi_threshold_dbm=...
```

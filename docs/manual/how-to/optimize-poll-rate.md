# Modbus: Optimize the poll rate

This guide shows how to reduce the logging interval when samples from Modbus devices are arriving too slowly. IEC 104 reads are fast, but in a session with both protocols a slow Modbus read also delays the IEC 104 samples, see [Polling and sample rate](../explanation/polling-and-sample-rate.md#iec-104).

## Steps

1. Go to **Project > Settings...** and open the **Log** page.
2. Lower the **Poll time (ms)** value (the default is `250 ms`).
3. Click **OK**.
4. Start logging and observe whether the actual sample rate meets the reduced interval.

If the interval is still slower than expected, the bottleneck is the Modbus communication, not the poll timer. Apply the steps below.

## Reduce Modbus overhead

**Remove unused registers.**
Each additional register adds at least one Modbus request. Remove registers you do not need.

**Group registers at consecutive addresses.**
ModbusScope reads consecutive addresses in a single packet. A gap between addresses forces a separate request. If your device allows it, arrange the registers you poll so their addresses are adjacent (e.g. `40001`, `40002`, `40003` rather than `40001`, `40010`, `40050`).

**Keep max consecutive registers high.**
**Max Consecutive Registers** in the **Devices** page of the Settings dialog defaults to `125`, the Modbus maximum. Only lower it if the device rejects large read requests: a lower value means more packets per poll cycle.

**Keep the connection persistent (TCP only).**
When **Keep Connection Persistent** is off, ModbusScope opens and closes the TCP socket each poll cycle. It is on by default; keep it on to avoid this overhead.

**Result:** After applying these changes, the effective sample rate should be closer to the configured poll interval.

## See also

- [Reference: Log settings](../reference/log-settings.md)
- [Reference: Device settings](../reference/device-settings.md)
- [Explanation: Polling and sample rate](../explanation/polling-and-sample-rate.md)

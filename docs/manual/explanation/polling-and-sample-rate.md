# Polling and sample rate

Understanding what determines the actual sample rate helps you configure ModbusScope to get the data resolution you need.

## The poll cycle

ModbusScope uses a timer to trigger poll cycles. Each cycle asks the adapters for the values of all active data points, appends the results to the graph, and then waits for the next timer tick. The **Poll time (ms)** setting on the **Log** page of the Settings dialog is the target period for this timer, but it is a lower bound, not a guarantee.

The actual interval is `max(poll_interval, time_to_read_all_data_points)`. If reading all data points takes longer than the configured interval, cycles stretch to accommodate it.

How long a read takes depends on the protocol.

## Modbus

Every poll cycle, the Modbus adapter sends read requests to the devices. These factors decide how long that takes:

**Number of registers.** Each additional register is at minimum one more value to request. More registers, more time.

**Gaps between register addresses.** Modbus allows reading a block of consecutive registers in a single request. The adapter groups consecutive addresses into batches automatically. When there is a gap between addresses, the batch must end and a new request must start for the next group. Each additional request adds the Modbus end-of-frame gap, a mandatory silence period on the bus, which is measured in milliseconds on slower serial speeds.

**Device response time.** The device must process the request and reply within the configured timeout. Slow devices or congested networks add latency to every request.

**Number of devices.** Reads to different devices cannot be merged. A session with two devices requires at least two separate exchanges, even if the registers are otherwise identical.

**TCP connection overhead.** When **Keep Connection Persistent** is off, the adapter opens and closes a TCP socket each poll cycle. The TCP handshake adds round-trip time. The setting is on by default, which avoids this.

The most effective actions for a faster rate, roughly in order of impact:

1. Remove registers you do not need.
2. Arrange register addresses to be consecutive (requires device firmware cooperation).
3. Keep **Keep Connection Persistent** on for TCP connections.
4. Increase **Max Consecutive Registers** in Device settings if the device supports it.
5. Lower the poll interval, but only after the steps above, because the transport latency sets a floor regardless of this setting.

## IEC 104

The IEC 104 adapter does not send a request per poll cycle. It returns the latest values the station has sent, so a read is fast. In a session with only IEC 104 devices, the poll time normally decides the sample rate. When Modbus devices are logged in the same session, each poll cycle waits for all adapters before it adds samples, so a slow Modbus read also delays the IEC 104 samples. How often a value changes on the graph depends on how often the station sends it. See [Protocol adapters](protocol-adapters.md#request-based-and-push-based-protocols).

## See also

- [Modbus: Optimize the poll rate (how-to)](../how-to/optimize-poll-rate.md)
- [Reference: Log settings](../reference/log-settings.md)
- [Reference: Device settings](../reference/device-settings.md)

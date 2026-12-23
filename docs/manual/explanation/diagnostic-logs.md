# Diagnostic logs

ModbusScope records log entries about the application and its communication with devices. This page explains what the severity levels and the most common messages mean, and how to use them to diagnose problems.

## Opening the logs

Go to **Help > Diagnostic logs...**. The window shows a live list of log entries. Each entry shows its time in milliseconds since ModbusScope started, its severity level, its source and the message. Use the checkboxes at the top to choose which severity levels are shown.

![Diagnostic logs window](<../_static/user_manual/diagnostic_logs.png>)

## Severity levels

**Info** entries record normal events: the application version and operating system, and when logging starts and stops. These give context when sharing logs with someone else.

**Warning** entries record problems, such as a failed connection, a device that does not respond, or an expression that cannot be evaluated. Start here when a signal shows no or invalid data. An entry `Data point ...: invalid` tells which data point is affected; the entries around it usually show the cause.

**Debug** entries contain detailed information, such as the registers in each Modbus read request and the values received. They are only recorded while **Enable extensive debug logging** is on, because they increase the size of the log a lot. While it is on, all entries are also appended to a file in the temporary folder; the window shows its path. Enable it only when the warnings are not enough to diagnose an issue.

## Exporting logs

Click **Export Logs** to save all log entries to a text file, including entries hidden by the filter. This is useful when reporting a problem, as it captures the exact sequence of events during a session.

To copy only some entries to the clipboard, select them, then right-click and choose **Copy**.

## Modbus

Communication problems with a Modbus device appear as warnings:

| Message | Meaning | What to check |
| --- | --- | --- |
| `Connection error: ...` | The connection could not be opened, or not within **Timeout (ms)** | IP address and port or serial port, device power, cabling, firewall |
| `Request Failed: ...` | The connection is open, but a request got no valid response. The message contains the reason, for example a timeout | Slave ID, and **Timeout (ms)** in the connection settings for a slow or overloaded device |
| `Modbus Exception: <code>` | The device responded with an error | The exception code, see below |

Common exception codes:

| Code | Name | Typical cause |
| --- | --- | --- |
| 1 | Illegal function | The device does not support the requested function code (e.g. coil reads on a device that has none) |
| 2 | Illegal data address | The register address does not exist on the device |
| 3 | Illegal data value | The request is malformed (e.g. requesting more registers than the protocol allows) |

## IEC 104

Communication problems with an IEC 104 station also appear as warnings:

| Message | Meaning | What to check |
| --- | --- | --- |
| `Connection <n> lost` | The connection could not be established, was closed, or the station did not acknowledge a message within **t1 ack timeout (s)** | IP address, port, network and firewall. Increase **t1** in the connection settings if the station is slow to acknowledge |
| `No interrogation confirmation for common address ...` | The station did not confirm a general interrogation within **Command Timeout (ms)** | Common address, and **Command Timeout (ms)** in the device settings for a slow station |

**t0 connect timeout (s)** limits how long the adapter waits for a connection. The adapter waits at most 5 seconds, so a higher value has no effect.

## See also

- [Modbus: Optimize the poll rate](../how-to/optimize-poll-rate.md)
- [Reference: Connection settings](../reference/connection-settings.md)
- [Reference: Device settings](../reference/device-settings.md)

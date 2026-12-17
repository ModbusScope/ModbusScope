# Protocol adapters

ModbusScope itself does not know any industrial protocol. All communication with devices is handled by a **protocol adapter**: a separate program, bundled with ModbusScope, that implements one protocol.

## What an adapter decides

The adapter defines everything that depends on the protocol:

- The settings of a connection and of a device. The **Connections** pages and the protocol fields on the **Devices** page of the Settings dialog are built from what the adapter describes.
- The syntax of a data point inside `${...}`, and how it is shown in the **Signals** dialog, for example *Holding register 40001, unsigned 16-bit*.
- Which data points are accepted. The adapter checks every data point and explains why it rejects one.
- Optional limits that depend on a license, see [Licensing](licensing.md).

ModbusScope handles everything that is the same for every protocol: signals, expressions, polling, the graph, projects and CSV files.

## Bundled adapters

| Adapter | Protocol | Transport |
| --- | --- | --- |
| Modbus | Modbus | TCP or serial (RTU) |
| IEC 104 | IEC 60870-5-104 | TCP |

Devices of different adapters can be logged in the same session.

## Request-based and push-based protocols

Modbus is request-based: every poll cycle, the adapter reads each data point from the device. The poll time and the speed of the bus decide how often a value is updated.

IEC 104 is push-based: the station sends values when they change, periodically, or in reply to a general interrogation. The adapter keeps the latest value of each data point and every poll cycle returns those values. A value therefore repeats on the graph until the station sends a new one. Directly after logging starts, data points have no value until the station answers the first general interrogation.

## See also

- [Connections and devices](connections-and-devices.md)
- [Reference: Data point syntax](../reference/register-syntax.md)

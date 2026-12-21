# Device settings reference

Open via **Project > Settings...** and select the **Devices** page. Each device has its own tab; use the **+** button to add one.

A device represents one addressable unit on a connection, for example a Modbus slave or an IEC 104 station. Each device uses one protocol adapter and is linked to a connection of that adapter. The protocol settings shown depend on the selected adapter.

## Common settings

| Setting | Type | Default | Description |
| --- | --- | --- | --- |
| Name | String | — | User-visible label for the device |
| Protocol adapter | Selection | — | Which protocol adapter this device uses |
| Device ID | Integer | Assigned automatically | ID used in data point references (`@DEVICE`). Read-only |
| Connection | Selection | First connection | The connection this device is on, listed by connection name |

## Modbus

![Modbus device settings](<../_static/user_manual/settings_device_modbus.png>)

| Setting | Type | Default | Description |
| --- | --- | --- | --- |
| Slave ID | Integer 1–247 | `1` | Modbus unit address of the slave |
| Max Consecutive Registers | Integer 1–125 | `125` | Maximum number of registers fetched in a single Modbus read request. Reduce if the device rejects large requests |
| 32-bit Little Endian | Checkbox | On | When on, 32-bit values (`32b`, `s32b`, `f32b`) are read in little-endian word order. Must match the device |

The response timeout is set on the connection, see [Connection settings](connection-settings.md).

## IEC 104

![IEC 104 device settings](<../_static/user_manual/settings_device_iec104.png>)

| Setting | Type | Default | Description |
| --- | --- | --- | --- |
| Common Address (CA) | Integer 1–65534 | `1` | Common address of the station. Each common address can be used only once per connection |
| Originator Address | Integer 0–255 | `0` | Originator address sent in the cause of transmission of outgoing commands |
| Interrogate On Start | Checkbox | On | Request all values from the station (general interrogation) when logging starts |
| Integrity GI Interval (s) | Integer | `0` | Repeat the general interrogation every this many seconds. `0` disables it |
| Command Timeout (ms) | Integer, minimum 100 | `10000` | Time to wait for the station to confirm a general interrogation before a diagnostic message is logged |

## See also

- [Connection settings](connection-settings.md)
- [Data point syntax: @DEVICE](register-syntax.md)
- [Explanation: Connections and devices](../explanation/connections-and-devices.md)
- [Modbus: Optimize the poll rate (how-to)](../how-to/optimize-poll-rate.md)

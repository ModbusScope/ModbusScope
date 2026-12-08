# Device settings reference

Open via **Project > Settings...** and select the **Devices** page. Each device has its own tab; use the **+** button to add one.

A device represents one Modbus slave. Each device is linked to a connection and carries the Modbus-protocol parameters for that slave.

## Settings

| Setting | Type | Default | Description |
| --- | --- | --- | --- |
| Name | String | — | User-visible label for the device |
| Protocol adapter | Selection | — | Which protocol adapter this device uses |
| Device ID | Integer | Assigned automatically | ID used in register expressions (`@DEVICE`). Read-only |
| Connection | Selection | First connection | The connection this device is on, listed by connection name |
| Slave ID | Integer 1–247 | `1` | Modbus unit address of the slave |
| Max Consecutive Registers | Integer 1–125 | `125` | Maximum number of registers fetched in a single Modbus read request. Reduce if the device rejects large requests |
| 32-bit Little Endian | Checkbox | On | When on, 32-bit values (`32b`, `s32b`, `f32b`) are read in little-endian word order. Must match the device |

The response timeout is set on the connection, see [Connection settings](connection-settings.md).

## See also

- [Connection settings](connection-settings.md)
- [Register syntax — @DEVICE](register-syntax.md)
- [Explanation: Connections and devices](../explanation/connections-and-devices.md)
- [Optimize poll rate (how-to)](../how-to/optimize-poll-rate.md)

# Connection settings reference

Open via **Project > Settings...** and select the **Connections [modbus]** page.

Each connection has its own tab. Click **+** to add a connection. Closing a tab removes the connection after a confirmation. The last connection cannot be removed.

## Common settings

| Setting | Type | Default | Description |
| --- | --- | --- | --- |
| Connection ID | Integer | Assigned automatically | Identifies the connection. Read-only |
| Connection Name | String | `Connection <n>` | User-visible label, also used as the tab title and in the device **Connection** field |
| Connection Type | `TCP` / `Serial` | `TCP` | Transport type. `Serial` is used for Modbus RTU |
| Timeout (ms) | Integer | `1000` | Time to wait for a response before reporting a timeout error |
| Keep Connection Persistent | Checkbox | On | When on, the connection stays open between poll cycles. Reconnects on error |

## TCP settings

Visible when **Connection Type** is `TCP`.

| Setting | Type | Example | Description |
| --- | --- | --- | --- |
| IP Address | IPv4 string | `192.168.1.10` | Address of the Modbus TCP slave |
| TCP Port | Integer 1–65535 | `502` | TCP port. The default Modbus port is `502` |

## Serial settings

Visible when **Connection Type** is `Serial`.

| Setting | Type | Example | Description |
| --- | --- | --- | --- |
| Serial Port Name | String | `COM3`, `/dev/ttyS0` | Local serial port name |
| Baud Rate | `1200` to `115200` | `9600` | Serial speed in bits per second. Must match the device |
| Parity | `None` / `Even` / `Odd` | `None` | Must match the device |
| Data Bits | `5` / `6` / `7` / `8` | `8` | Number of data bits per frame. Must match the device |
| Stop Bits | `1` / `1.5` / `2` | `1` | Number of stop bits per frame. Must match the device |

## See also

- [Device settings](device-settings.md)
- [Configure a TCP connection (how-to)](../how-to/configure-tcp-connection.md)
- [Configure an RTU connection (how-to)](../how-to/configure-rtu-connection.md)
- [Explanation: Connections and devices](../explanation/connections-and-devices.md)

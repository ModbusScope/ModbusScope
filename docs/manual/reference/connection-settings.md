# Connection settings reference

Open via **Project > Settings...** and select the connections page of the protocol adapter: **Connections [modbus]** or **Connections [iec104]**.

Each connection has its own tab. Click **+** to add a connection. Closing a tab removes the connection after a confirmation. The last connection cannot be removed.

## Common settings

| Setting | Type | Default | Description |
| --- | --- | --- | --- |
| Connection ID | Integer | Assigned automatically | Identifies the connection. Read-only |
| Connection Name | String | `Connection <n>` | User-visible label, also used as the tab title and in the device **Connection** field |

## Modbus

Page **Connections [modbus]**.

| Setting | Type | Default | Description |
| --- | --- | --- | --- |
| Connection Type | `TCP` / `Serial` | `TCP` | Transport type. `TCP` is used for Modbus TCP, `Serial` for Modbus RTU |
| Timeout (ms) | Integer | `1000` | Time to wait for a response before reporting a timeout error |
| Keep Connection Persistent | Checkbox | On | When on, the connection stays open between poll cycles. Reconnects on error |

### TCP settings

Visible when **Connection Type** is `TCP`.

| Setting | Type | Example | Description |
| --- | --- | --- | --- |
| IP Address | IPv4 string | `192.168.1.10` | Address of the Modbus TCP slave |
| TCP Port | Integer 1–65535 | `502` | TCP port. The default Modbus port is `502` |

### Serial settings

Visible when **Connection Type** is `Serial`.

| Setting | Type | Example | Description |
| --- | --- | --- | --- |
| Serial Port Name | String | `COM3`, `/dev/ttyS0` | Local serial port name |
| Baud Rate | `1200` to `115200` | `9600` | Serial speed in bits per second. Must match the device |
| Parity | `None` / `Even` / `Odd` | `None` | Must match the device |
| Data Bits | `5` / `6` / `7` / `8` | `8` | Number of data bits per frame. Must match the device |
| Stop Bits | `1` / `1.5` / `2` | `1` | Number of stop bits per frame. Must match the device |

## IEC 104

Page **Connections [iec104]**. An IEC 104 connection is always TCP.

| Setting | Type | Default | Description |
| --- | --- | --- | --- |
| IP Address | String | `127.0.0.1` | Host name or IP address of the controlled station or gateway |
| TCP Port | Integer 1–65535 | `2404` | TCP port. The default IEC 104 port is `2404` |
| k (max unacked APDUs) | Integer 1–32767 | `12` | Maximum number of unacknowledged messages a sender may have outstanding |
| w (ack threshold) | Integer 1–32767 | `8` | Acknowledge at the latest after `w` received messages. Must not exceed `k` |
| t0 connect timeout (s) | Integer 1–255 | `30` | Timeout for establishing the TCP connection |
| t1 ack timeout (s) | Integer 1–255 | `15` | Timeout waiting for the acknowledgement of a sent message |
| t2 ack delay (s) | Integer 1–255 | `10` | Maximum delay before acknowledging received messages. Must be lower than `t1` |
| t3 keep-alive idle (s) | Integer 1–172800 | `20` | Idle time before a keep-alive test message is sent |
| Reconnect Automatically | Checkbox | On | Reopen the connection after it is lost and request all values again |

The parameters `k`, `w` and `t0` to `t3` have the defaults of the IEC 60870-5-104 standard and rarely need changing.

## See also

- [Device settings](device-settings.md)
- [Modbus: Configure a TCP connection (how-to)](../how-to/configure-tcp-connection.md)
- [Modbus: Configure an RTU connection (how-to)](../how-to/configure-rtu-connection.md)
- [IEC 104: Configure a connection (how-to)](../how-to/configure-iec104-connection.md)
- [Explanation: Connections and devices](../explanation/connections-and-devices.md)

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

![Modbus TCP connection settings](<../_static/user_manual/settings_connection_modbus_TCP.png>)

| Setting | Type | Example | Description |
| --- | --- | --- | --- |
| IP Address | IPv4 string | `192.168.1.10` | Address of the Modbus TCP slave |
| TCP Port | Integer 1–65535 | `502` | TCP port. The default Modbus port is `502` |

### Serial settings

Visible when **Connection Type** is `Serial`.

![Modbus serial connection settings](<../_static/user_manual/settings_connection_modbus_Serial.png>)

| Setting | Type | Example | Description |
| --- | --- | --- | --- |
| Serial Port Name | String | `COM3`, `/dev/ttyS0` | Local serial port name |
| Baud Rate | `1200` to `115200` | `9600` | Serial speed in bits per second. Must match the device |
| Parity | `None` / `Even` / `Odd` | `None` | Must match the device |
| Data Bits | `5` / `6` / `7` / `8` | `8` | Number of data bits per frame. Must match the device |
| Stop Bits | `1` / `1.5` / `2` | `1` | Number of stop bits per frame. Must match the device |

## IEC 104

Page **Connections [iec104]**. An IEC 104 connection is always TCP.

![IEC 104 connection settings](<../_static/user_manual/settings_connection_iec104.png>)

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

## Modbus bridge

The Modbus bridge is a Modbus TCP server built into the Modbus adapter. External Modbus TCP clients, such as a SCADA system, an HMI or a second tool, connect to the bridge and reach the same device that ModbusScope is logging from. The bridge requires a valid adapter license, see [Licensing](../explanation/licensing.md).

### Bridge settings

Page **Connections [modbus]**, visible for both `TCP` and `Serial` connections. The name in parentheses is the key in the adapter configuration.

| Setting | Type | Default | Description |
| --- | --- | --- | --- |
| Bridge Enabled (`bridgeEnabled`) | Checkbox | Off | Turns the bridge on for this connection |
| Bridge Host (`bridgeHost`) | String | `127.0.0.1` | Address the bridge listens on. The default only accepts clients on the same PC. Use `0.0.0.0` to accept clients from other machines. The bridge has no authentication: any client that can reach it can read and write the device |
| Bridge Port (`bridgePort`) | Integer 1–65535 | `502` | TCP port the bridge listens on. Must be set when the bridge is enabled; `502` is the value filled in for a new connection. On Linux, ports below `1024` usually need elevated privileges |

Each combination of bridge host and port can be used by only one connection.

### How the bridge forwards requests

- The bridge is a transparent proxy. Every request is forwarded unchanged to the device, including the unit ID (slave address). One bridge can therefore reach several slaves behind the same connection.
- The response of the device, including any Modbus exception, is sent back to the client unchanged.
- All function codes are forwarded, reads and writes alike. A write from a bridge client reaches the device, even if that client disconnects before the reply comes back.
- The connection to the device can be TCP or serial. With a serial connection, the bridge converts Modbus TCP to Modbus RTU.

### When the bridge is available

- The bridge only runs while ModbusScope is logging. It starts listening when logging starts and stops when logging stops.
- The bridge and logging share one connection to the device. With TCP, no second connection to the device is opened. With serial, the bridge only works once the logging connection to the serial port is open, and answers exception `0x0B` before that.
- If the license is no longer valid when logging starts, the bridge is not started and a warning appears in the [diagnostic logs](../explanation/diagnostic-logs.md).

### Several clients

- Several clients can use the bridge at the same time. Their requests share the device connection with the polling of ModbusScope.
- The requests of one client are handled one at a time, in the order they were sent. When a client sends several requests without waiting, the bridge holds the later ones until the earlier one is answered, so responses come back in order.
- A client that keeps sending while its requests are not answered (more than about 4 KB queued) is disconnected.
- Response time grows with the number of clients and with the polling load, especially on serial links. Set the client timeouts high enough to allow for this.

### Error responses

| Response | Cause |
| --- | --- |
| Exception `0x0B` (Gateway Target Device Failed to Respond) | The device is unreachable, the request timed out (see **Timeout (ms)**), or the connection to the device is not open yet |
| Any other exception code | Returned by the device itself and passed through unchanged |

### Configuration errors

When the bridge settings are invalid, logging does not start and ModbusScope shows the error of the adapter.

| Message | Solution |
| --- | --- |
| `Modbus bridge requires a valid license` | Install a valid license, see [Install an adapter license](../how-to/install-license.md), or turn off **Bridge Enabled** |
| `bridgePort is required when bridgeEnabled is true` | Set a **Bridge Port** |
| `Bridge endpoint <host:port> is used by more than one connection` | Give each connection its own combination of **Bridge Host** and **Bridge Port** |
| `Bridge (<host:port>) points to the connection's own upstream address` | The bridge of a TCP connection would forward to itself. Choose a different **Bridge Port** or **Bridge Host** |

## See also

- [Device settings](device-settings.md)
- [Modbus: Configure a TCP connection (how-to)](../how-to/configure-tcp-connection.md)
- [Modbus: Configure an RTU connection (how-to)](../how-to/configure-rtu-connection.md)
- [IEC 104: Configure a connection (how-to)](../how-to/configure-iec104-connection.md)
- [Explanation: Connections and devices](../explanation/connections-and-devices.md)

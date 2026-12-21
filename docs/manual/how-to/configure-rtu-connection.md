# Modbus: Configure an RTU connection

This guide shows how to add and configure a Modbus RTU (serial) connection in ModbusScope.

## Steps

1. Go to **Project > Settings...** and open the **Connections [modbus]** page.
2. Select the tab of the connection you want to configure, or click **+** to add a connection.
3. Set **Connection Type** to `Serial`.
4. Set **Serial Port Name** to the port name on your system (e.g. `COM3` on Windows, `/dev/ttyS0` on Linux).
5. Set **Baud Rate** to match the device (common values: `9600`, `19200`, `115200`).
6. Set **Parity** to match the device (`None`, `Even`, or `Odd`).
7. Set **Data Bits** to match the device (typically `8`).
8. Set **Stop Bits** to match the device (typically `1` or `2`).

   ![Modbus serial connection settings](<../_static/user_manual/settings_connection_modbus_Serial.png>)

9. Set **Timeout (ms)** to the maximum time in milliseconds to wait for a response.
10. Click **OK**.

**Result:** The connection is saved. You can now link a device to it in the **Devices** page of the Settings dialog: set **Protocol adapter** to the Modbus adapter, select this connection and set the **Slave ID**.

> All serial parameters (baud rate, parity, data bits, stop bits) must match the settings on the physical Modbus bus. A mismatch will prevent communication.

## See also

- [Reference: Connection settings](../reference/connection-settings.md)
- [Modbus: Configure a TCP connection](configure-tcp-connection.md)

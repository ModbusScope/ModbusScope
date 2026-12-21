# Modbus: Configure a TCP connection

This guide shows how to add and configure a Modbus TCP connection in ModbusScope.

## Steps

1. Go to **Project > Settings...** and open the **Connections [modbus]** page.
2. Select the tab of the connection you want to configure, or click **+** to add a connection.
3. Set **Connection Type** to `TCP`.
4. Enter the **IP Address** of the Modbus TCP slave (IPv4 only, e.g. `192.168.1.10`).
5. Enter the **TCP Port** number (default Modbus port is `502`).

   ![Modbus TCP connection settings](<../_static/user_manual/settings_connection_modbus_TCP.png>)

6. Set **Timeout (ms)** to the maximum time in milliseconds to wait for a response before giving up.
7. Leave **Keep Connection Persistent** on to keep the TCP socket open between poll cycles. This reduces connection overhead and is recommended for fast polling.
8. Click **OK**.

**Result:** The connection is saved. You can now link a device to it in the **Devices** page of the Settings dialog: set **Protocol adapter** to the Modbus adapter, select this connection and set the **Slave ID**.

## See also

- [Reference: Connection settings](../reference/connection-settings.md)
- [Modbus: Configure an RTU connection](configure-rtu-connection.md)

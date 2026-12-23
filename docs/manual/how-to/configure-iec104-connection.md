# IEC 104: Configure a connection

This guide shows how to add an IEC 60870-5-104 station to ModbusScope.

## Add the connection

1. Go to **Project > Settings...** and open the **Connections [iec104]** page.
2. Select the tab of the connection you want to configure, or click **+** to add a connection.
3. Enter the **IP Address** of the controlled station or gateway.
4. Enter the **TCP Port** (default IEC 104 port is `2404`).

   ![IEC 104 connection settings](<../_static/user_manual/settings_connection_iec104.png>)

5. Leave the other settings at their defaults unless the station requires different values.

## Add the device

1. Open the **Devices** page and click **+**.
2. Set **Name**, set **Protocol adapter** to the IEC 104 adapter and select the connection you just configured.
3. Set **Common Address (CA)** to the common address of the station.

   ![IEC 104 device settings](<../_static/user_manual/settings_device_iec104.png>)

4. Click **OK**.

**Result:** The device is saved. Add signals with the information object address (IOA) of each data point, for example `${4025@2}` for IOA 4025 on device 2. After logging starts, values appear once the station answers the general interrogation, see [Protocol adapters](../explanation/protocol-adapters.md#request-based-and-push-based-protocols).

## See also

- [Reference: Connection settings](../reference/connection-settings.md#iec-104)
- [Reference: Device settings](../reference/device-settings.md#iec-104)
- [Reference: Data point syntax](../reference/register-syntax.md#iec-104)

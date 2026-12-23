# Your first logging session

This tutorial walks you through a complete ModbusScope session from a fresh installation to a saved CSV file. You will connect to a Modbus TCP device, add three signals, log data, and export it.

Devices of other protocols, such as IEC 104, follow the same steps with their own connection and device settings.

**What you need:**

- ModbusScope installed on your computer ([download](https://modbusscope.com/downloads/))
- A Modbus TCP device reachable on your network (this tutorial uses `192.168.1.10`, port `502`, slave ID `1`)
- Three holding-register data points at addresses `40001`, `40002`, `40003`

If your device uses different values, substitute them at each step.

---

## Step 1 — Add a connection

1. Open ModbusScope. On first start the **Quick Start** dialog appears; you can reopen it later via **Help > Quick Start...**.
2. Go to **Project > Settings...** (or click **Settings...** in the toolbar) and open the **Connections [modbus]** page. A first connection is already there.
3. Set **Connection Type** to `TCP`.
4. Set **IP Address** to `192.168.1.10`.
5. Set **TCP Port** to `502`.

   ![Modbus connection settings](<../_static/user_manual/settings_connection_modbus_TCP.png>)

6. Leave **Timeout (ms)** at the default.

## Step 2 — Configure the device

1. In the Settings dialog, open the **Devices** page. A first device is already there.
2. Select the **Device 1** tab.
3. Set **Name** to `My device`.
4. Set **Protocol adapter** to the Modbus adapter and set **Connection** to the connection you just configured.
5. Set **Slave ID** to `1` (the Modbus slave ID of the device).

   ![Modbus device settings](<../_static/user_manual/settings_device_modbus.png>)

6. Click **OK**.

## Step 3 — Add signals

1. Click **Signals** in the toolbar.
2. In the panel on the right, set the name to `Signal 1` and select `My device`.
3. Fill in the address fields for holding register 0 (`40001` in Modicon notation). The **Expression** section shows `${h0}`.
4. Click **Add to table**. The panel keeps the device and the address fields.

   ![Signals dialog](<../_static/user_manual/add_register_dialog.png>)

5. Change the name to `Signal 2` and the address to 1, then click **Add to table**.
6. Change the name to `Signal 3` and the address to 2, then click **Add to table**.
7. Click **OK**.

## Step 4 — Start logging

1. Click **Start logging**.

The graph starts updating in real time. Each signal appears as a line.

You can pan and zoom the live graph at any time: scroll to zoom, drag to pan. This is useful for inspecting recent samples while logging continues.

> If the graph shows no data or the status bar shows connection errors, verify the IP address, port, and slave ID in Steps 1 and 2.

## Step 5 — Navigate the graph

The **Scale options** panel at the bottom of the window controls how the axes scale.

1. Under **X-axis**, select **Sliding window** and set the interval to `60` seconds.

   The graph now shows only the last 60 seconds of data, scrolling forward as new samples arrive.

   ![Graph with a 60-second sliding window](<../_static/user_manual/logging_session.png>)

2. On the **Y1 axis** tab, select **Window auto-scale**.

   The y-axis rescales automatically to the values visible in the current x-window.

You can also navigate with the mouse: scroll to zoom both axes, drag to pan. To zoom a single axis, click its label first, then scroll or drag. Double-click an axis label to reset it to auto-scale.

## Step 6 — Stop logging

1. Click **Stop logging** when you have collected enough data.

The graph stops updating. You can continue to pan and zoom the captured data before exporting it.

## Step 7 — Export to CSV

1. Go to **File > Save Data File As...**.
2. Choose a folder and file name.
3. Click **Save**.

**Result:** You have a `.csv` file containing timestamps and the values of all three signals, one column each.

---

## What's next

- [Navigate the graph: scaling, zoom, and pan](../how-to/navigate-the-graph.md)
- [Add a second connection and device](../how-to/configure-tcp-connection.md)
- [Connect to an IEC 104 station](../how-to/configure-iec104-connection.md)
- [Write expressions to convert or combine data point values](../how-to/write-expressions.md)
- [Save your signal configuration as a project file](../how-to/save-restore-project.md)

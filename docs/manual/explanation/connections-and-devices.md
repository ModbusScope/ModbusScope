# Connections and devices

ModbusScope separates the concepts of a connection and a device. Users new to the application sometimes expect to configure everything in one dialog, so this distinction is worth understanding before you set up your first session.

## What a connection is

A connection describes the transport: how bytes move between the computer running ModbusScope and the device, for example a TCP socket (an IP address and port) or a serial port. The protocol adapter opens and manages this transport for you. Each adapter has its own **Connections** page in the Settings dialog.

## What a device is

A device describes one addressable unit on a connection, with the protocol parameters to reach it, for example a Modbus slave ID or an IEC 104 common address. Each device uses one protocol adapter and is linked to exactly one connection of that adapter.

## Why they are separate

A single connection can reach several devices. You model this by creating one connection and one device per unit. All devices share the connection, but each has its own address.

This structure also lets you mix transports and protocols in the same logging session: create a connection for each transport and link a device to each.

## How data points tie in

A signal reads one or more data points. The `@DEVICE` part of a data point reference, for example `${40001@2}`, selects the device. ModbusScope uses the device's adapter, connection and protocol parameters to read it. Data points on different devices can be logged in the same session.

## Modbus

A connection is a TCP socket or a serial port, with its response timeout. A device is a Modbus slave, identified by its slave ID.

On an RS-485 RTU bus, a dozen sensors may share the same serial port but have different slave IDs: one connection, one device per slave. The same applies to a TCP gateway that bridges a serial bus: it presents each slave on the same IP address and port with a different unit ID.

## IEC 104

A connection is the TCP link to a controlled station or a gateway. A device is one common address (CA) behind that connection. A gateway that combines several stations on one link is one connection with one device per common address.

## See also

- [Protocol adapters](protocol-adapters.md)
- [Reference: Connection settings](../reference/connection-settings.md)
- [Reference: Device settings](../reference/device-settings.md)

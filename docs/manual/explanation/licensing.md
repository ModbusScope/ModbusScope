# Licensing

Some adapters, including the bundled Modbus adapter, enforce limits (for example on the number of devices or data points) unless a license is installed. This page explains how adapter licensing works. To request or install a license, see [Install an adapter license](../how-to/install-license.md).

The IEC 104 adapter does not use a license.

## Licenses belong to adapters

A license is issued for one adapter, not for ModbusScope as a whole. Each adapter checks its own license and decides its own limits. The **About** dialog (**Help > About...**) therefore lists the license state per adapter, next to the software license the adapter is distributed under (for example `GPL-3.0-only`).

## Verification before installation

The adapter verifies a license file before it is installed. A license that is expired, tampered with or otherwise invalid is never installed. Because the adapter does the verification, it must be running, and older adapters that cannot verify licenses need to be updated first.

ModbusScope shows who a valid license was issued to and asks for confirmation before installing it, so a license issued to someone else is not installed by mistake. An installed license replaces the previous one.

A new license takes effect the next time the adapter is initialized, for example after restarting ModbusScope.

## Limitations without a license

Limits vary by adapter and may change over time, so they are not listed here. See [modbusscope.com](https://modbusscope.com/) for current details. If your configuration exceeds what an adapter currently allows, ModbusScope shows a warning in the device settings and signals dialogs that points to **Help > About > Request License**.

Some features also require a valid license. The [Modbus bridge](../reference/connection-settings.md#modbus-bridge) of the Modbus adapter is only available when a valid license is installed.

## See also

- [Install an adapter license (how-to)](../how-to/install-license.md)
- [Protocol adapters](protocol-adapters.md)
- [Reference: Device settings](../reference/device-settings.md)

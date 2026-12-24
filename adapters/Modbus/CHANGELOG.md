# Changelog

## v1.0.0 - 24/12/2026

### Added

- The `adapter.initialize`, `adapter.describe` and `adapter.inspectLicense` license object reports `company` and `terms` from the signed license, so the host can show whom a license belongs to and under which terms

### Changed

- **Breaking:** Only v2 licenses are accepted; v1 (beta) licenses are reported invalid and must be reissued
- **Breaking:** The Modbus gateway is renamed to Modbus bridge. The connection fields `gatewayEnabled`/`gatewayHost`/`gatewayPort` become `bridgeEnabled`/`bridgeHost`/`bridgePort`, and `adapter.describe` `capabilities.gateway` becomes `capabilities.bridge`
- The Modbus bridge serves concurrent clients instead of answering a request with `ServerDeviceBusy` (0x06) while another is in flight
- `adapter.inspectLicense` details come from the signed license `payload` only; the unsigned `display` object is never read
- License expiry is checked against the new release-train date 2026-12-24; a license that expires before that date is not valid for this release
- A license file that exists but cannot be read is reported as `invalid` instead of `notFound`
- A license whose `expires` field is present but empty or not an exact `YYYY-MM-DD` date is rejected instead of being accepted
- The Modbus bridge disconnects a client that keeps sending requests without reading the responses

### Fixed

- Fix the Modbus bridge misreading the requests that follow a malformed frame received in parts

## v0.0.6 - 03/11/2026

### Added

- `adapter.describe` reports a user-facing `protocolName` (`"modbus"`) alongside the stable `name` identifier
- `adapter.describe` config schema marks `devices[].connectionId` with `x-ref` (`collection`, `value`, `label`) so hosts can render a connection picker
- Add `adapter.inspectLicense`: verifies the license file at a given `path` (signature, product, expiry against the train date) and reports it in the same shape as the `adapter.describe` `license` object, so the host can confirm a license before installing it

### Changed

- `MODBUSADAPTER_LICENSE_PATH` is now read by the adapter itself and passed to licensecore as a path override; same name and same `DEBUG` gate, so development builds keep it and tagged releases compile it out
- License files larger than 64 KiB are rejected as invalid without being read in full

## v0.0.5 - 08/10/2026

### Changed

- Remove the `MODBUSADAPTER_ENABLE_GATEWAY` environment variable: the Modbus gateway is now available whenever a valid license is present, and gateway fields are always part of `adapter.describe`

## v0.0.4 - 01/10/2026

### Fixed

- Fix `adapter.readData` staying rejected with "Read already in progress" for up to 5s after `adapter.stop`/`adapter.start` interrupted a Modbus read that was still in flight

### Changed

- Debug-only functionality is gated on a new `ADAPTER_DEBUG_FEATURES` CMake option (default `ON`) rather than on `CMAKE_BUILD_TYPE`. Release artifacts stay fully optimized (and are now linked with `-s`), while CI turns the option off for tag builds only: master and feature branch pre-releases again report the `-<git-branch>+<commit-hash>` version suffix that became unreachable when CI moved to always-Release, and tagged releases report a bare semver
- `MODBUSADAPTER_LICENSE_PATH` is now gated on `DEBUG` instead of `QT_DEBUG`, so it follows `ADAPTER_DEBUG_FEATURES`: present in development builds, compiled out of tagged releases
- Bump the `licensecore` `dfetch.yaml` pin to pick up the `DEBUG` gate change from DummyAdapter (the `shared/` pin is unchanged — those files were not refreshed)
- Remove the stale `shared/licensecore/` tree, a leftover from when `licensecore` lived under `shared/` upstream; nothing referenced it and it held a divergent second copy of `licenseverify.cpp`
- `GIT_BRANCH` now prefers `GITHUB_REF_NAME`; `actions/checkout` leaves a detached HEAD, so CI builds previously reported the literal branch name `HEAD`
- **Breaking: adapter protocol version 2.** `adapter.readData` reports quality via an explicit `state`/`flags` model instead of a flat `valid` boolean; this adapter declares no `capabilities.quality` and never reports a flag, so every point is still simply `good` or `invalid`. `adapter.initialize`/`adapter.describe` negotiate a `protocolVersion`. See `docs/plan/quality-descriptors-implementation-plan.md` (IEC104Adapter repo).

## v0.0.3 - 08/09/2026

### Added

- Add initial implementation of Modbus gateway (disabled for now)
- Add license verification
- Add limit of 5 registers in free version
- Add `MODBUSADAPTER_LICENSE_PATH` env var to override the license file path in debug builds
- Update schema to control order of UI elements in the settings dialog

### Changed

- Update the license file path (now `~/.config/ModbusScope/licenses/<adapter>.lic`)
- License expiry is now checked against the release-train date (the `x.y.0` feature release date) instead of the build date, so security patch releases never invalidate a license that covered the feature release
- Change supported devices to 2 in free version
- Update capabilities
  - Remove unused `supportsHotReload` and `requiresRestartOn`
  - Add `mbcCompatible`

### Fixed

- Fixed and updated logging messages
- Fix register list debug log printing a pointer address instead of the register list contents

## v0.0.2 - 07/05/2026

### Added

- Add `adapter.stop` method to stop Modbus polling without terminating the adapter process

### Changed

- Limited number of devices for now
- `adapter.dataPointSchema`:
  - `dataType` in `addressSchema` now includes `enum` and `x-enumLabels`
  - `defaults` now provides the initial `objectType`, `address`, and `dataType` values
  - Available data types are moved inline into the schema property

## v0.0.1 - 25/04/2026

Initial version of the adapter for the Modbus protocol.

# Inkanini RS485 Industrial Security Gateway

Inkanini is a proposed inline OT security gateway for legacy industrial equipment using RS-485, particularly Modbus RTU. It aims to inspect serial frames at the edge, enforce device/function/register policies, reject unsafe traffic, and provide local event visibility without requiring replacement of the control system.

The target environments include small and medium manufacturers, food-processing and packaging plants, cold-chain operations, and commercial building automation. The bakery oven/mixer events in this repository are an example demonstration, not the product's industry limit.

## Current prototype status

This repository is a demonstration scaffold, not a production-ready industrial firewall:

- The dashboard and simulator generate illustrative events; they do not prove that physical traffic was blocked.
- The firmware under `firmware/src` uses AVR registers and AVR headers. It is not an ESP32 DevKit V1 implementation and contains no Wi-Fi stack.
- The gateway serves HTTP, enables Socket.IO CORS for any origin, and exposes `/api/inject` without authentication. It is not safe to expose to an untrusted network or the Internet.
- WPA3/EAP-TLS, TLS/mTLS, API authentication, ESP32 Secure Boot, flash encryption, signed OTA updates, and JTAG/debug lockdown are not implemented here.

Do not treat the dashboard's simulated relay, event counters, or status labels as physical hardware state.

## Intended security architecture

1. Keep the device and management services on an isolated OT network/VLAN, with no direct public Internet access. Use an on-premises gateway for telemetry.
2. Prefer wired, local-only management. If Wi-Fi is required, use a dedicated OT SSID with WPA3 Enterprise/EAP-TLS where supported, unique device identities, and restrictive network access rules.
3. Encrypt and authenticate management and telemetry links with TLS/mTLS. Require authentication and role-based authorization for administrative actions; restrict CORS and firewall access.
4. On an ESP32 production target, enable Secure Boot, flash encryption, signed OTA validation, protected key storage, and production debug/JTAG restrictions.
5. Keep serial filtering local to the edge device so dashboard or network outages do not disable the intended enforcement path.

These are deployment requirements and design goals, not protections currently delivered by this demo. They require hardware-specific implementation, key provisioning, and independent validation.

## Project layout

```text
firmware/
  include/  - demo configuration and module declarations
  src/      - AVR-oriented UART, Modbus validation, and watchdog example
gateway/    - Express, Socket.IO, and RS-485 serial bridge
dashboard/  - industrial SOC view and bakery example simulator controls
```

## Run the local demonstration

Requirements: Node.js 18 or newer.

```bash
cd gateway
npm install
npm start
```

Open `http://localhost:3000`. To inject example events, run in another terminal:

```bash
cd gateway
npm run sim
```

The simulator sends illustrative accepted reads and rejected write/fuzzing events through the gateway's REST injection endpoint. Keep this demo on a trusted local machine/network.

## Connect the Wokwi ESP32 simulation to this dashboard

The local Node gateway already accepts `POST /api/inject` and forwards packets to the dashboard over Socket.IO. Wokwi's public Wi-Fi gateway cannot reach your computer's `localhost`; use the Wokwi Private IoT Gateway to connect the simulator to the local gateway.

1. Start the dashboard gateway on port 3001:

   ```powershell
   cd gateway
   $env:PORT = "3001"
   npm start
   ```

2. In the Wokwi `sketch.ino`, connect to the documented Wokwi Wi-Fi channel and point the HTTP client at the local gateway:

   ```cpp
   WiFi.begin("Wokwi-GUEST", "", 6);
   const char* serverUrl = "http://host.wokwi.internal:3001/api/inject";
   ```

   Use `serverUrl` as the URL passed to `HTTPClient::begin()`. Keep the sketch's JSON body compatible with the event fields shown in the Event Injection API section.

3. In the Wokwi editor, press `F1` and enable **Private Wokwi IoT Gateway**, then start the simulation. The private gateway is required for simulator-to-host access and may require a Wokwi paid plan.
4. Open `http://localhost:3001`, choose **Enter workspace**, and trigger a Wokwi event. It should appear in the dashboard's event log.

The Wokwi Public Gateway returned a 503 during testing, and the deployed Vercel page does not currently provide `/api/inject`. Those are separate from the local gateway path above. Do not expose the unauthenticated local demo endpoint through a public tunnel.

## Demo configuration

- Serial baud: 9600
- Default serial port: `COM3`
- Override serial port: `SERIAL_PORT=COM5 npm start`
- Override HTTP port: `PORT=4000 npm start`
- Demo Modbus slave ID: `0x01`
- Demo read function: `0x03`
- Example oven/mixer register limits: `firmware/include/config.h`

These values are bakery-demo defaults, not universal industrial policy. A real deployment must be configured and tested against the site's device map and safety requirements.

## Event injection API

```text
POST /api/inject
Content-Type: application/json
```

Example:

```json
{
  "type": "override",
  "verdict": "BLOCKED",
  "simpleText": "Blocked unsafe write",
  "rawHex": "01 06 00 01 0D AC D8 B4",
  "reason": "Unauthorized write command"
}
```

This endpoint is intentionally simple for the local demo and has no authentication or transport encryption. Do not expose it to untrusted clients.

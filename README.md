# UE5 IoT Bridge

**Bidirectional HTTP communication between Unreal Engine 5 and external systems.**

A lightweight C++ actor pattern that lets Unreal Engine send and receive data from any HTTP endpoint — webhook automation platforms, IoT sensor networks, AI services, REST APIs, or any system that speaks HTTP/JSON. Built and field-tested as part of [TerraOptics](https://www.terraoptics.io), a real-time digital twin platform for ranch operations.

---

## What This Is

A single C++ actor class (`AHttpService`) that:

- **Sends** JSON POST requests to any HTTP endpoint from within UE5
- **Receives** JSON responses and broadcasts them as Blueprint-bindable delegates
- **Exposes** the webhook URL as an editable property in the UE5 Details panel
- **Works** with any external system — n8n, Node-RED, Make, custom APIs, cloud functions

This is not a plugin. It's a clean, documented architecture pattern you can drop into any UE5 project and adapt.

---

## Architecture

```
┌─────────────────────────────────────────────────────────┐
│                    UNREAL ENGINE 5                       │
│                                                         │
│   ┌──────────────┐     ┌──────────────────────────┐     │
│   │  Game Logic   │────▶│    AHttpService Actor     │     │
│   │  (Blueprint)  │◀────│                          │     │
│   │              │     │  SendMessage()  ──────────┼──── POST ───▶  External System
│   │  OnReply     │     │  OnResponseReceived  ◀───┼──── Response   (n8n, API, IoT)
│   │  Event       │     │                          │     │
│   └──────────────┘     │  WebhookURL (editable)   │     │
│                        └──────────────────────────┘     │
└─────────────────────────────────────────────────────────┘
                              │
                              ▼
                 ┌──────────────────────┐
                 │   External Systems   │
                 │                      │
                 │  • Webhook platforms  │
                 │    (n8n, Make, etc.)  │
                 │  • IoT gateways      │
                 │  • AI services       │
                 │  • REST APIs         │
                 │  • Cloud functions   │
                 │  • Database APIs     │
                 └──────────────────────┘
```

### Data Flow

**Outbound (UE5 → External):**
1. Blueprint calls `SendMessage("sensor_reading_123")`
2. Actor constructs JSON: `{"event": "user_message", "payload": {"message": "sensor_reading_123"}}`
3. HTTP POST sent to configured webhook URL
4. External system processes the request

**Inbound (External → UE5):**
1. External system returns JSON response: `{"status": "ok", "data": {"reply": "Gate closed successfully"}}`
2. Actor parses response and extracts reply string
3. `OnResponseReceived` delegate fires in Blueprint with the reply
4. Blueprint handles the response (display, trigger action, update UI, etc.)

---

## Files

```
Source/
├── HttpServiceActor.h      ← Header: class declaration, delegate, properties
├── HttpServiceActor.cpp     ← Implementation: HTTP request/response handling
```

Two files. No dependencies beyond UE5's built-in HTTP module.

---

## Setup

### 1. Add HTTP Module Dependency

In your project's `.Build.cs` file, add `"HTTP"` and `"Json"` to your module dependencies:

```csharp
PublicDependencyModuleNames.AddRange(new string[] {
    "Core", "CoreUObject", "Engine", "InputCore",
    "HTTP", "Json", "JsonUtilities"
});
```

### 2. Add Source Files

Copy `HttpServiceActor.h` and `HttpServiceActor.cpp` into your project's `Source/` directory. Update the `API` macro to match your module name (replace `YOUR_MODULE_API`).

### 3. Create Blueprint

1. In UE5 Content Browser: **Right-click → Blueprint Class → select HttpServiceActor as parent**
2. Name it `BP_HttpService`
3. Place the Blueprint actor in your level

### 4. Configure Webhook URL

Select the actor in the level → Details panel → set **WebhookURL** to your endpoint.

### 5. Wire Up Blueprint Logic

In the Blueprint Event Graph:

```
Event BeginPlay
  └── Bind Event to OnResponseReceived → [Your OnReply handler]
        └── SendMessage("hello from UE5")

OnReply (Custom Event)
  └── Print String (Reply)
```

**BeginPlay** binds the response delegate, then sends an initial message. When the external system responds, **OnReply** fires and you handle the reply however you want — display it, trigger game logic, update a UI widget, control an actuator.

---

## Example: UE5 ↔ n8n ↔ AI Agent

This is the pattern used in TerraOptics to connect Unreal Engine to an AI reasoning agent via n8n workflow automation:

```
UE5 Actor                    n8n Workflow                   AI Service
──────────                   ────────────                   ──────────
SendMessage("check herd") → Webhook receives POST      → Claude API processes
                            → Routes to AI agent node       query
                            → Formats response          ← Returns analysis
OnResponseReceived()     ← Webhook responds with JSON  ← "2 animals outside
                                                           geofence zone B"
Blueprint displays alert
in 3D environment
```

The n8n workflow handles all the complexity — routing, API calls, data transformation, error handling. The UE5 actor just sends and receives JSON. This separation means you can change your entire backend without touching a line of C++.

---

## Adapting for Your Domain

The JSON structure is intentionally simple and can be modified for any use case:

| Domain | Outbound Event | Inbound Response |
|--------|---------------|-----------------|
| **IoT/Digital Twin** | `{"event": "sensor_query", "payload": {"sensor_id": "temp_01"}}` | `{"data": {"reply": "22.5°C, normal range"}}` |
| **Smart Building** | `{"event": "hvac_command", "payload": {"zone": "floor_3", "action": "cool"}}` | `{"data": {"reply": "HVAC zone 3 cooling activated"}}` |
| **Manufacturing** | `{"event": "line_status", "payload": {"line_id": "assembly_2"}}` | `{"data": {"reply": "97.2% efficiency, no alerts"}}` |
| **Logistics** | `{"event": "vehicle_query", "payload": {"fleet_id": "truck_14"}}` | `{"data": {"reply": "En route, ETA 23 min"}}` |

Modify `SendMessage()` to construct whatever JSON schema your external system expects. Modify `OnResponseReceivedInternal()` to parse whatever JSON schema your external system returns.

---

## Requirements

- Unreal Engine 5.4+ (tested on 5.7)
- HTTP and Json modules (built into UE5, no external dependencies)

---

## About TerraOptics

TerraOptics is a real-time digital twin platform that fuses IoT infrastructure, satellite livestock tracking (via [Ceres Tag](https://www.cerestag.com)), and AI agents into an RTS-inspired operational interface — built on Unreal Engine 5. This HttpService actor is the communication backbone that connects the UE5 environment to all external data sources and automation systems.

- **Website:** [terraoptics.io](https://www.terraoptics.io)
- **Live Application:** [app.terraoptics.io](https://www.app.terraoptics.io)
- **Built by:** [BioSync Labs](https://www.biosynclabs.com)

---

## License

MIT License. Use it, adapt it, ship it.

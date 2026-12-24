# N47 diagnostic discovery

Target vehicle: E91 320d Touring 2011, N47D20C, CIC HIGH. Actual DDE variant and CIC firmware must be identified on the vehicle. Existing MOIP route evidence is from an N57 E90, not this vehicle.

## Phase 1: identity only

Use the existing MOIP API on a dedicated worker, never the HMI thread. Start with a single physical DDE identification request (KWP 1A 80, target 12, candidate tester F7). Treat negative responses and timeouts as unknown compatibility, not permission to probe arbitrary services. Do not automatically retry or scan other ECUs. Record the raw response and route for offline analysis. Close the session after the request. No autostart.

The existing transport accepts clear-DTC and some dynamic-DID services. The proposed N47 module must enforce its own stricter request policy before calling transport: initially only the exact identity request above. No DTC clearing, coding, actuation, session changes or dynamic DID configuration.

## Phase 2: validate live values

Do not copy N57 identifiers into an N47 profile. Match the exact identified DDE variant against legitimately available diagnostic descriptions, then compare individual decoded values with a trusted diagnostic tool on the same vehicle.

| Signal | Unit | Initial status |
|---|---|---|
| Engine speed | rpm | Unmapped |
| Vehicle speed | km/h | Unmapped |
| Coolant temperature | deg C | Unmapped |
| Oil temperature | deg C | Availability unknown |
| Boost pressure | kPa absolute | Unmapped |
| Ambient pressure | kPa absolute | Unmapped |
| Intake air temperature | deg C | Unmapped |
| Supply voltage | V | Unmapped |
| Fuel consumption | l/h | Availability unknown |
| Engine torque | Nm | Availability unknown |

Derived gauge boost requires validated ambient pressure. Derived power requires validated torque and RPM; label it estimated. Never substitute zero for missing data.

## Phase 3: performance budget

Initial experimental polling: at most one outstanding request, at most one request per second, only while the app is visible. Stop on app close, network loss or repeated errors. No background polling, no busy loops, no HMI-thread blocking. Raise rates only after measured bus and HMI performance on a bench.

## Acceptance

Host tests for request policy, malformed responses, missing data and stale values; SH4 build; bench verification; stationary vehicle verification against a trusted tool. No in-motion testing by the driver. This document defines a proposed design, not an implemented or validated N47 plugin.

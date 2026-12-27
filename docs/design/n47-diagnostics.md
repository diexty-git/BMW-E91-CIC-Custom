# N47 diagnostic discovery

Target vehicle: E91 320d Touring 2011, N47D20C, CIC HIGH. Actual DDE variant and CIC firmware must be identified on the vehicle. Existing MOIP route evidence is from an N57 E90, not this vehicle.

## Phase 1: identity only

Use the existing MOIP API on a dedicated worker, never the HMI thread. Start with a single physical DDE identification request (KWP 1A 80, target 12, candidate tester F7). Treat negative responses and timeouts as unknown compatibility, not permission to probe arbitrary services. Do not automatically retry or scan other ECUs. Record the raw response and route for offline analysis. Close the session after the request. No autostart.

The existing transport accepts clear-DTC and some dynamic-DID services. The proposed N47 module must enforce its own stricter request policy before calling transport: initially only the exact identity request above. No DTC clearing, coding, actuation, session changes or dynamic DID configuration.

### Offline candidate report intake

If an existing experimental renderer export `N47_DDE_IDENTITY.TXT` is
available, inspect it without connecting to any vehicle:

```
python tools/check_n47_identity_report.py /path/to/N47_DDE_IDENTITY.TXT
```

The validator accepts only the exporter's one-line format, candidate route
12/F7, and a bounded positive identity response for the requested service.
It outputs a response fingerprint and size, **not** the raw opaque payload.
A structurally valid report is not authenticated and does not establish a
DDE variant, CIC firmware or permission to enable live data. Keep real
reports out of Git and CI artifacts. An existing ISTA identification report
is a separate source of evidence, not this raw export format; its DDE and
CIC identification fields must be reviewed independently.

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


## Offline OBD capture preview

The Linux host preview accepts reassembled standard SAE J1979 Mode 01
request/response pairs from an explicitly selected ECU. It does not send
requests, accept raw CAN framing or establish the CIC-to-DDE route. See
[standard PID reference](https://www.csselectronics.com/pages/obd2-pid-table-on-board-diagnostics-j1979).
A capture is a plain text file with four fields per line: elapsed milliseconds
(decimal, 0–60000), ECU response address (hex), request bytes (hex) and response
bytes (hex). All rows must use the selected ECU and be monotonic. The bundled
test fixture is synthetic.

| Value | Mode 01 PID |
|---|---|
| RPM | 0C |
| Coolant, oil, intake air | 05, 5C, 0F |
| Absolute MAP, ambient pressure | 0B, 33 |
| Speed, control module voltage, fuel rate | 0D, 42, 5E |
| Actual torque percent and reference torque | 62, 63 |

Torque is derived only from a fresh actual-percent/reference pair from the
same ECU, within 500 ms. Requested torque (61) is ignored. Negative torque
is not displayed by these positive-only gauges. RPM and torque are then paired
for estimated power. Unsupported, invalid and stale values are not substituted.
Standard support varies by ECU; neither PID support nor this exact DDE has
been confirmed on the target car. The candidate CIC request policy remains
identity-only until the variant and actual response layout are established.


## Renderer data source lifecycle

The private N47DataOps adapter accepts a validated decoded snapshot from a
cooperative source on its own thread. The renderer starts it explicitly,
acquires the same process-local gate used for identity jobs, and samples
at most once per second. A source must bound open/sample operations by the
provided monotonic deadlines, check cancellation, clean up a failed open and
close its transport without blocking indefinitely. A failed sample clears
the mailbox and ends the job. Opening the diagnostic view or exiting
Sport Displays cancels the source; the controller joins only after completion.
The renderer uses that mailbox for freshness and needle animation; until a
source is configured it displays NO DATA SOURCE. There is no automatic start,
car polling, real DDE adapter or coordination with other CIC processes.


### Derived readings and invalidation

Estimated power uses engine RPM multiplied by positive actual torque in Nm
and the angular conversion 2π/60; the result in kW is divided by 0.73549875
for metric horsepower (PS). Gauge boost is (absolute manifold pressure
minus ambient pressure) / 100, in bar. Both inputs must be valid and fresh;
timestamps must differ by no more than 500 ms. A reading becomes stale
at the maximum age, not after it. Zero with valid inputs is distinct from
missing data; invalid or nonfinite derived inputs suppress the gauge.
An implausible but structurally valid OBD reply invalidates the affected
reading and advances the receive clock, preventing older replies from
resurrecting it. These are generic calculations, not a calibrated N47 map.


A worker source must honor the monotonic open (3 s) and sample (1 s)
deadlines and cancellation. The worker discards late successful returns,
clears the mailbox and closes the source. It cannot forcibly interrupt an
uncooperative callback; target sources must implement bounded I/O.


For compound torque, the full measurement interval is retained (oldest
constituent timestamp and span to newest constituent). The 500 ms window
must cover RPM and both torque inputs, including across a 32-bit clock wrap.
Torque may remain valid when estimated power is unavailable.

#This project is currently being worked on!

# Drone Project

Modular firmware for UAVwings - longterm project, where the goal is to build fully working flight controller that competes with Arudiplot or Betaflight

## Gitlab structure

```
drone/
├── hardware/
│   ├── sensors/       # IMU, GPS, barometr, ultrasound
│   └── peripherals/   # Motors, ESC, camera
├── control/
│   ├── stabilization/ # PID regulators
│   ├── navigation/    # Naviagtion, waypoints
│   └── rc/            # RC controll
├── communication/
│   ├── telemetry/     # telemetry
│   └── protocols/     # UART, SPI, I2C, MAVLink
├── integration/       # All together
├── lib/               # shared libraries (math, filters)
└── docs/              # Documentation
```

## build

```bash
mkdir build && cd build
cmake ..
make
```

## MIlestones

- [ ] v0.1 — Senzory (IMU, GPS, barometr)
- [ ] v0.2 — Stabilizace (PID)
- [ ] v0.3 — Navigace & RC
- [ ] v1.0 — Plná integrace

# 🚁 Drone Project

Modulární firmware pro dron psaný v C/C++.

## Struktura projektu

```
drone/
├── hardware/
│   ├── sensors/       # IMU, GPS, barometr, ultrazvuk
│   └── peripherals/   # Motory, ESC, kamera
├── control/
│   ├── stabilization/ # PID regulátory
│   ├── navigation/    # Navigace, waypoints
│   └── rc/            # RC ovládání
├── communication/
│   ├── telemetry/     # Telemetrie
│   └── protocols/     # UART, SPI, I2C, MAVLink
├── integration/       # Vše dohromady
├── lib/               # Sdílené knihovny (math, filtry)
└── docs/              # Dokumentace
```

## Sestavení

```bash
mkdir build && cd build
cmake ..
make
```

## Větve

| Větev | Účel |
|---|---|
| `main` | Stabilní, otestovaný kód |
| `develop` | Aktivní vývoj |
| `feature/*` | Nové funkce |

## Milníky

- [ ] v0.1 — Senzory (IMU, GPS, barometr)
- [ ] v0.2 — Stabilizace (PID)
- [ ] v0.3 — Navigace & RC
- [ ] v1.0 — Plná integrace

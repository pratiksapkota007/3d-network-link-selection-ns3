# Learning-Based Link Selection in 3D Networks, ns-3 Prototype

This repository contains a minimal ns-3 prototype for **learning-based link selection** in an integrated **ground, UAV, and LEO satellite** network.

The current version is a research scaffold, not a full 3GPP-accurate system. It models three candidate links between a moving rover and an edge node, then switches among them using a utility-based decision rule that accounts for:

- throughput proxy
- delay proxy
- outage risk
- handover penalty
- energy cost proxy

## Project idea

Future 3D networks will not rely only on terrestrial base stations. Devices may dynamically connect to:

- **Ground base stations**
- **UAV relays**
- **LEO satellites**

The main research question is how to choose the best link, or multi-connectivity set, while avoiding ping-pong handovers and maintaining reliability.

## Current repository contents

```text
.
├── .gitignore
├── LICENSE
├── README.md
├── run.sh
├── scratch/
│   └── 3d-link-select.cc
└── results/
    └── .gitkeep
```

## Requirements

- ns-3.47 or compatible CMake-based ns-3 installation
- C++ compiler supported by ns-3
- NetAnim, optional, for visualization

## How to use

This code is meant to live inside an ns-3 tree.

### Option 1, copy into an existing ns-3 installation

Copy the source file into your ns-3 `scratch/` folder:

```bash
cp scratch/3d-link-select.cc ~/ns-3.47/scratch/
cd ~/ns-3.47
./ns3 build
./ns3 run "3d-link-select --simTime=20 --decisionPeriod=1 --handoverPenalty=2"
```

### Option 2, clone this repository inside your ns-3 workspace

If you want to keep this repo next to ns-3, copy the file manually into `scratch/` before building.

## Output

### Terminal output

The simulation prints one line per decision interval:

- simulation time
- selected link
- estimated rate
- delay
- outage probability
- measured receive throughput
- total handovers

Example:

```text
5, link=0, estRateMbps=40, delayMs=10, outageProb=0.02, rxMbps=28.8, handovers=1
```

### NetAnim output

The program generates:

```text
3d-link-select.xml
```

Open it in NetAnim to visualize node motion and packet activity.

## Current link model

### Ground link
- high throughput
- low delay
- periodic blockage

### UAV link
- medium throughput
- medium delay
- relatively stable

### LEO link
- lower throughput
- higher delay
- visibility window effect

## Current decision policy

The current implementation uses a **greedy utility-based selector**:

```text
utility = rate - switch_cost - delay_cost - outage_cost - energy_cost
```

This is a placeholder for future work such as:

- contextual bandits
- PPO or SAC based RL
- model predictive control
- multi-connectivity selection
- geometry-aware blockage models

## Suggested next steps

- add real 3D geometry, altitude-aware channels
- replace static utility with a learning policy
- add packet error models for outages
- log results to CSV automatically
- compare with hysteresis and time-to-trigger baselines

## License

This repository currently uses the MIT License for convenience. Change it if your project or institution requires something else.

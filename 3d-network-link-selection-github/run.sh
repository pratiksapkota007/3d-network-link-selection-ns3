#!/usr/bin/env bash
set -e

NS3_DIR="${NS3_DIR:-$HOME/ns-3.47}"

if [ ! -d "$NS3_DIR" ]; then
  echo "ns-3 directory not found: $NS3_DIR"
  echo "Set it explicitly, for example: NS3_DIR=$HOME/ns-3.47 ./run.sh"
  exit 1
fi

cp scratch/3d-link-select.cc "$NS3_DIR/scratch/"
cd "$NS3_DIR"
./ns3 build
./ns3 run "3d-link-select --simTime=20 --decisionPeriod=1 --handoverPenalty=2"

// scratch/3d-link-select.cc
//
// Minimal ns-3 research scaffold for learning-based link selection in an
// integrated ground-air-space network.
//
// Build:  ./ns3 build
// Run:    ./ns3 run "3d-link-select --simTime=20 --decisionPeriod=1 --handoverPenalty=2"
// Output: 3d-link-select.xml (open in NetAnim)

#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/mobility-module.h"
#include "ns3/applications-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/netanim-module.h"

#include <array>
#include <cmath>
#include <iostream>
#include <sstream>

using namespace ns3;

enum LinkId { GROUND = 0, UAV = 1, LEO = 2 };

struct LinkProfile
{
  DataRate rate;
  Time delay;
  double outageProb;
  double energyCost;
};

static LinkProfile
GetLinkProfile (LinkId link, Time t)
{
  double sec = t.GetSeconds ();

  if (link == GROUND)
    {
      bool blocked = (std::fmod (sec, 20.0) < 4.0);
      return { DataRate (blocked ? "2Mbps" : "40Mbps"),
               MilliSeconds (10),
               blocked ? 0.40 : 0.02,
               1.0 };
    }

  if (link == UAV)
    {
      return { DataRate ("15Mbps"),
               MilliSeconds (25),
               0.05,
               1.4 };
    }

  bool visible = (std::fmod (sec, 60.0) < 35.0);
  return { DataRate (visible ? "8Mbps" : "500Kbps"),
           MilliSeconds (80),
           visible ? 0.08 : 0.60,
           1.8 };
}

static uint32_t
SelectLinkGreedy (Time now, uint32_t current, double handoverPenalty)
{
  double bestU = -1e18;
  uint32_t best = current;

  for (uint32_t a = 0; a < 3; ++a)
    {
      LinkProfile p = GetLinkProfile ((LinkId)a, now);

      double mbps = p.rate.GetBitRate () / 1e6;
      double switchCost = (a == current) ? 0.0 : handoverPenalty;
      double delayCost = 0.02 * p.delay.GetMilliSeconds ();
      double outageCost = 10.0 * p.outageProb;
      double energyCost = 0.2 * p.energyCost;

      double u = mbps - switchCost - delayCost - outageCost - energyCost;

      if (u > bestU)
        {
          bestU = u;
          best = a;
        }
    }
  return best;
}

int
main (int argc, char *argv[])
{
  double simTime = 20.0;
  double decisionPeriod = 1.0;
  double handoverPenalty = 2.0;
  bool enableAnim = true;

  CommandLine cmd;
  cmd.AddValue ("simTime", "Simulation time in seconds", simTime);
  cmd.AddValue ("decisionPeriod", "Decision period in seconds", decisionPeriod);
  cmd.AddValue ("handoverPenalty", "Penalty for switching links (utility units)", handoverPenalty);
  cmd.AddValue ("enableAnim", "Enable NetAnim XML output", enableAnim);
  cmd.Parse (argc, argv);

  NodeContainer nodes;
  nodes.Create (2);

  InternetStackHelper internet;
  internet.Install (nodes);

  std::array<NetDeviceContainer, 3> devs;
  std::array<Ipv4InterfaceContainer, 3> ifaces;

  for (uint32_t i = 0; i < 3; ++i)
    {
      PointToPointHelper p2p;
      p2p.SetDeviceAttribute ("DataRate", StringValue ("50Mbps"));
      p2p.SetChannelAttribute ("Delay", StringValue ("10ms"));
      devs[i] = p2p.Install (nodes.Get (0), nodes.Get (1));
    }

  Ipv4AddressHelper addr;
  for (uint32_t i = 0; i < 3; ++i)
    {
      std::ostringstream base;
      base << "10." << (i + 1) << ".0.0";
      addr.SetBase (Ipv4Address (base.str ().c_str ()), "255.255.255.0");
      ifaces[i] = addr.Assign (devs[i]);
    }

  MobilityHelper mobility;
  mobility.SetMobilityModel ("ns3::ConstantVelocityMobilityModel");
  mobility.Install (nodes);

  auto roverMob = nodes.Get (0)->GetObject<ConstantVelocityMobilityModel> ();
  roverMob->SetPosition (Vector (0.0, 0.0, 0.0));
  roverMob->SetVelocity (Vector (1.0, 0.2, 0.0));

  auto edgeMob = nodes.Get (1)->GetObject<ConstantVelocityMobilityModel> ();
  edgeMob->SetPosition (Vector (80.0, 0.0, 0.0));
  edgeMob->SetVelocity (Vector (0.0, 0.0, 0.0));

  uint16_t port = 9000;
  PacketSinkHelper sink ("ns3::UdpSocketFactory", InetSocketAddress (Ipv4Address::GetAny (), port));
  ApplicationContainer sinkApp = sink.Install (nodes.Get (1));
  sinkApp.Start (Seconds (0.0));
  sinkApp.Stop (Seconds (simTime));

  OnOffHelper onoff ("ns3::UdpSocketFactory", Address ());
  onoff.SetAttribute ("OnTime", StringValue ("ns3::ConstantRandomVariable[Constant=1]"));
  onoff.SetAttribute ("OffTime", StringValue ("ns3::ConstantRandomVariable[Constant=0]"));
  onoff.SetAttribute ("DataRate", StringValue ("30Mbps"));
  onoff.SetAttribute ("PacketSize", UintegerValue (1200));

  Address defaultRemote = InetSocketAddress (ifaces[0].GetAddress (1), port);
  onoff.SetAttribute ("Remote", AddressValue (defaultRemote));

  ApplicationContainer srcApp = onoff.Install (nodes.Get (0));
  srcApp.Start (Seconds (0.5));
  srcApp.Stop (Seconds (simTime));

  Ptr<OnOffApplication> onoffApp = DynamicCast<OnOffApplication> (srcApp.Get (0));

  AnimationInterface *anim = nullptr;
  if (enableAnim)
    {
      anim = new AnimationInterface ("3d-link-select.xml");
      anim->EnablePacketMetadata (true);
      anim->SetMobilityPollInterval (Seconds (0.1));
      anim->SetMaxPktsPerTraceFile (0);
      anim->UpdateNodeDescription (nodes.Get (0), "Rover");
      anim->UpdateNodeDescription (nodes.Get (1), "Edge");
    }

  auto setRouteTo = [&] (uint32_t linkIdx)
  {
    Address remote = InetSocketAddress (ifaces[linkIdx].GetAddress (1), port);
    onoffApp->SetAttribute ("Remote", AddressValue (remote));
  };

  uint32_t current = 0;
  uint32_t handovers = 0;
  setRouteTo (current);

  Ptr<PacketSink> sinkPtr = DynamicCast<PacketSink> (sinkApp.Get (0));
  uint64_t lastRx = 0;

  for (double t = decisionPeriod; t <= simTime; t += decisionPeriod)
    {
      Simulator::Schedule (Seconds (t), [&, t] ()
      {
        Time now = Seconds (t);

        uint32_t chosen = SelectLinkGreedy (now, current, handoverPenalty);
        if (chosen != current)
          {
            handovers++;
            current = chosen;
            setRouteTo (current);
          }

        LinkProfile p = GetLinkProfile ((LinkId)current, now);

        uint64_t rx = sinkPtr->GetTotalRx ();
        double rxMbps = (rx - lastRx) * 8.0 / (decisionPeriod * 1e6);
        lastRx = rx;

        std::cout << now.GetSeconds ()
                  << ", link=" << current
                  << ", estRateMbps=" << (p.rate.GetBitRate () / 1e6)
                  << ", delayMs=" << p.delay.GetMilliSeconds ()
                  << ", outageProb=" << p.outageProb
                  << ", rxMbps=" << rxMbps
                  << ", handovers=" << handovers
                  << std::endl;
      });
    }

  Simulator::Stop (Seconds (simTime));
  Simulator::Run ();
  Simulator::Destroy ();

  if (anim)
    {
      delete anim;
    }

  return 0;
}

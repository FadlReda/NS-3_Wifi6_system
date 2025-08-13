#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/yans-wifi-helper.h"
#include "ns3/mobility-module.h"
#include "ns3/wifi-module.h"
#include "ns3/applications-module.h"
#include "ns3/ssid.h"
#include <cmath>

using namespace ns3;

NS_LOG_COMPONENT_DEFINE ("Wifi6Example");

int main (int argc, char *argv[])
{
  uint32_t numSta = 50;
  double distance = 2.0;
  double simulationTime = 10.0;

  CommandLine cmd;
  cmd.Parse (argc, argv);

  // Create nodes
  NodeContainer wifiStaNodes;
  wifiStaNodes.Create (numSta);
  NodeContainer wifiApNode;
  wifiApNode.Create (1);
// Configure PHY and channel
  YansWifiChannelHelper channel = YansWifiChannelHelper::Default();
  YansWifiPhyHelper phy;
  phy.SetChannel (channel.Create ());

  // Configure MAC and standard
  WifiHelper wifi;
  wifi.SetStandard (WIFI_STANDARD_80211ax);
  wifi.SetRemoteStationManager ("ns3::ConstantRateWifiManager",
                                "DataMode", StringValue ("HeMcs9"),
                                "ControlMode", StringValue ("HeMcs9"));

  WifiMacHelper mac;
  Ssid ssid = Ssid ("ns3-wifi6");

  mac.SetType ("ns3::StaWifiMac",
               "Ssid", SsidValue (ssid),
               "ActiveProbing", BooleanValue (false));
  NetDeviceContainer staDevices = wifi.Install (phy, mac, wifiStaNodes);
MobilityHelper mobility;
  Ptr<ListPositionAllocator> positionAlloc = CreateObject<ListPositionAllocator> ();
  for (uint32_t i = 0; i < numSta; ++i)
    {
      double x = distance * i;
      positionAlloc->Add (Vector (x, 0.0, 0.0));
    }
  positionAlloc->Add (Vector (0.0, 10.0, 0.0)); // AP position
  mobility.SetPositionAllocator (positionAlloc);
  mobility.SetMobilityModel ("ns3::ConstantPositionMobilityModel");
  mobility.Install (wifiStaNodes);
  mobility.Install (wifiApNode);

  // Print STA distances to AP
  for (uint32_t i = 0; i < numSta; ++i)
    {
      Ptr<MobilityModel> staMobility = wifiStaNodes.Get (i)->GetObject<MobilityModel> ();
      Ptr<MobilityModel> apMobility = wifiApNode.Get (0)->GetObject<MobilityModel> ();
      double dist = staMobility->GetDistanceFrom (apMobility);
      std::cout << "STA[" << i << "] to AP distance: " << dist << " meters" << std::endl;
    }

  // Install Internet stack
  InternetStackHelper stack;
  stack.Install (wifiApNode);
  stack.Install (wifiStaNodes);
Ipv4AddressHelper address;
  address.SetBase ("192.168.1.0", "255.255.255.0");
  Ipv4InterfaceContainer staInterfaces = address.Assign (staDevices);
  Ipv4InterfaceContainer apInterface = address.Assign (apDevice);

  // UDP Server on AP
  uint16_t port = 4000;
  UdpServerHelper server (port);
  ApplicationContainer serverApp = server.Install (wifiApNode.Get (0));
  serverApp.Start (Seconds (0.0));
  serverApp.Stop (Seconds (simulationTime));

  // UDP Client on each STA
  for (uint32_t i = 0; i < numSta; ++i)
    {
      UdpClientHelper client (apInterface.GetAddress (0), port);
      client.SetAttribute ("MaxPackets", UintegerValue (500));
      client.SetAttribute ("Interval", TimeValue (MilliSeconds (1))); // Packet every 1ms
      client.SetAttribute ("PacketSize", UintegerValue (1024));
      ApplicationContainer clientApp = client.Install (wifiStaNodes.Get (i));
      clientApp.Start (Seconds (1.0));
      clientApp.Stop (Seconds (simulationTime));
    }
// Enable pcap tracing for Wireshark
  phy.SetPcapDataLinkType (WifiPhyHelper::DLT_IEEE802_11_RADIO);
  phy.EnablePcap ("wifi6-output", apDevice.Get (0), true);

  Simulator::Stop (Seconds (simulationTime));
  Simulator::Run ();
  Simulator::Destroy ();

  return 0;
}


/*
 * SPDX-License-Identifier: GPL-2.0-only
 */

#include "ns3/applications-module.h"
#include "ns3/core-module.h"
#include "ns3/internet-module.h"
#include "ns3/network-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/packet-sink-helper.h"
#include "ns3/traffic-control-helper.h"
#include "ns3/rmcat-constants.h"
#include "ns3/rmcat-receiver.h"
#include "ns3/rmcat-sender.h"
#include "ns3/nada-controller.h"


// Default Network Topology
//
//       10.1.1.0
// n0 -------------- n1
//    point-to-point
//

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("FirstScriptExample");

const uint32_t RMCAT_DEFAULT_RMIN  =  150000;  // in bps: 150Kbps
const uint32_t RMCAT_DEFAULT_RMAX  = 50000000;  // in bps: 1.5Mbps
const uint32_t RMCAT_DEFAULT_RINIT =  150000;  // in bps: 150Kbps

const uint32_t TOPO_DEFAULT_BW     = 9000000;    // in bps: 1Mbps
const uint32_t TOPO_DEFAULT_PDELAY =      5;    // in ms:   50ms
const uint32_t TOPO_DEFAULT_QDELAY =     300;    // in ms:  300ms

static void InstallApps (bool nada,
                         Ptr<Node> sender,
                         Ptr<Node> receiver,
                         uint16_t port,
                         float initBw,
                         float minBw,
                         float maxBw,
                         float startTime,
                         float stopTime)
{
    Ptr<RmcatSender> sendApp = CreateObject<RmcatSender> ();
    Ptr<RmcatReceiver> recvApp = CreateObject<RmcatReceiver> ();

    sender->AddApplication (sendApp);
    receiver->AddApplication (recvApp);

    if (nada) {
        sendApp->SetController (std::make_shared<rmcat::NadaController> ());
    }
    Ptr<Ipv4> ipv4 = receiver->GetObject<Ipv4> ();
    Ipv4Address receiverIp = ipv4->GetAddress (1, 0).GetLocal ();
    sendApp->Setup (receiverIp, port); // initBw, minBw, maxBw);


    const auto fps = 60.;
    auto innerCodec = new syncodecs::StatisticsCodec{fps};
    auto codec = new syncodecs::ShapedPacketizer{innerCodec, DEFAULT_PACKET_SIZE};
    sendApp->SetCodec (std::shared_ptr<syncodecs::Codec>{codec});

    recvApp->Setup (port);

    sendApp->SetStartTime (Seconds (startTime));
    sendApp->SetStopTime (Seconds (stopTime));

    recvApp->SetStartTime (Seconds (startTime));
    recvApp->SetStopTime (Seconds (stopTime));
}

void changeBw(NetDeviceContainer &devices,const std::string &bw)
{
    std::cout << "change bw\n";
    Ptr<PointToPointNetDevice> dev = DynamicCast<PointToPointNetDevice>(devices.Get(0));
    dev->SetAttribute("DataRate", StringValue(bw));
}

int
main(int argc, char* argv[])
{
    int nRmcat = 1;
    int nTcp = 0;
    int nUdp = 0;
    bool log = false;
    bool nada = true;
    std::string strArg  = "strArg default";

    CommandLine cmd;
    cmd.AddValue ("rmcat", "Number of RMCAT (NADA) flows", nRmcat);
    cmd.AddValue ("tcp", "Number of TCP flows", nTcp);
    cmd.AddValue ("udp", "Number of UDP flows", nUdp);
    cmd.AddValue ("log", "Turn on logs", log);
    cmd.AddValue ("nada", "true: use NADA, false: use dummy", nada);
    cmd.Parse (argc, argv);

    if (log) {
        LogComponentEnable ("RmcatSender", LOG_INFO);
        LogComponentEnable ("RmcatReceiver", LOG_INFO);
        LogComponentEnable ("Packet", LOG_FUNCTION);
    }

    // configure default TCP parameters
    Config::SetDefault ("ns3::TcpSocket::DelAckCount", UintegerValue (0));
    Config::SetDefault ("ns3::TcpL4Protocol::SocketType", StringValue ("ns3::TcpNewReno"));
    Config::SetDefault ("ns3::TcpSocket::SegmentSize", UintegerValue (1000));

    const uint64_t linkBw   = TOPO_DEFAULT_BW;
    const uint32_t msDelay  = TOPO_DEFAULT_PDELAY;
    const uint32_t msQDelay = TOPO_DEFAULT_QDELAY;

    const float minBw =  RMCAT_DEFAULT_RMIN;
    const float maxBw =  RMCAT_DEFAULT_RMAX;
    const float initBw = RMCAT_DEFAULT_RINIT;

    const float endTime = 1000.;

    NodeContainer nodes;
    nodes.Create(2); 
                            
    PointToPointHelper pointToPoint;
    pointToPoint.SetDeviceAttribute ("DataRate", DataRateValue  (DataRate (linkBw)));
    pointToPoint.SetChannelAttribute ("Delay", TimeValue (MilliSeconds (msDelay)));
    auto bufSize = std::max<uint32_t> (DEFAULT_PACKET_SIZE, linkBw * msQDelay / 8000);
    // pointToPoint.SetQueue ("ns3::DropTailQueue",
    //                        "Mode", StringValue ("QUEUE_MODE_BYTES"),
    //                        "MaxBytes", UintegerValue (bufSize));
    NetDeviceContainer devices = pointToPoint.Install (nodes);

    InternetStackHelper stack;
    stack.Install (nodes);
    Ipv4AddressHelper address;
    address.SetBase ("10.1.1.0", "255.255.255.0");
    address.Assign (devices);

    // Uncomment to capture simulated traffic
    // pointToPoint.EnablePcapAll ("rmcat-example");

    // disable tc for now, some bug in ns3 causes extra delay
    TrafficControlHelper tch;
    tch.Uninstall (devices);

    int port = 8000;
    nRmcat = std::max<int> (0, nRmcat); // No negative RMCAT flows
    for (size_t i = 0; i < (unsigned int) nRmcat; ++i) {
        auto start = 10. * i;
        auto end = std::max (start + 1., endTime - start);
        InstallApps (nada, nodes.Get (0), nodes.Get (1), port++,
                     initBw, minBw, maxBw, start, end);
    }


    std::cout << "Running Simulation..." << std::endl;
    Simulator::Schedule(Seconds(200), &changeBw, devices, "3Mbps");
    Simulator::Schedule(Seconds(400), &changeBw, devices, "5Mbps");
    Simulator::Schedule(Seconds(800), &changeBw, devices, "8Mbps");
    Simulator::Run();
    Simulator::Destroy();
    return 0;
}

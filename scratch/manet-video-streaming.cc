/*
 * MANET Video Streaming Simulation: AODV vs OLSR with Gauss-Markov Mobility
 *
 * Compares AODV (reactive) and OLSR (proactive) routing protocols for
 * UDP video-like streaming traffic over a WiFi 802.11g ad-hoc network.
 * Supports both Gauss-Markov and RandomWaypoint mobility models.
 * Collects metrics via FlowMonitor: throughput, delay, jitter, PDR.
 */

#include "ns3/aodv-module.h"
#include "ns3/applications-module.h"
#include "ns3/core-module.h"
#include "ns3/flow-monitor-module.h"
#include "ns3/internet-module.h"
#include "ns3/mobility-module.h"
#include "ns3/network-module.h"
#include "ns3/olsr-module.h"
#include "ns3/yans-wifi-helper.h"

#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("ManetVideoStreaming");

class VideoStreamingExperiment
{
  public:
    void Run();
    void CommandSetup(int argc, char** argv);

  private:
    Ptr<Socket> SetupPacketReceive(Ipv4Address addr, Ptr<Node> node);
    void ReceivePacket(Ptr<Socket> socket);
    void CheckThroughput();
    void PrintFlowMonitorStats();

    uint32_t m_port{9};
    uint32_t m_bytesTotal{0};
    uint32_t m_packetsReceived{0};
    int m_nNodes{30};
    int m_nSinks{5};
    double m_totalTime{300.0};
    double m_warmupTime{100.0};
    double m_txp{20.0};
    double m_nodeSpeed{5.0};
    double m_areaSize{500.0};
    double m_alpha{0.75};

    std::string m_protocolName{"AODV"};
    std::string m_mobilityModel{"GaussMarkov"};
    std::string m_csvFileName{"manet-video-streaming.csv"};
    std::string m_summaryFileName{"manet-video-streaming-summary.csv"};

    bool m_traceMobility{false};

    FlowMonitorHelper m_flowmonHelper;
    Ptr<FlowMonitor> m_flowmon;
};

static inline std::string
PrintReceivedPacket(Ptr<Socket> socket, Ptr<Packet> packet, Address senderAddress)
{
    std::ostringstream oss;
    oss << Simulator::Now().GetSeconds() << " node " << socket->GetNode()->GetId();
    if (InetSocketAddress::IsMatchingType(senderAddress))
    {
        InetSocketAddress addr = InetSocketAddress::ConvertFrom(senderAddress);
        oss << " rx from " << addr.GetIpv4();
    }
    return oss.str();
}

void
VideoStreamingExperiment::ReceivePacket(Ptr<Socket> socket)
{
    Ptr<Packet> packet;
    Address senderAddress;
    while ((packet = socket->RecvFrom(senderAddress)))
    {
        m_bytesTotal += packet->GetSize();
        m_packetsReceived += 1;
        NS_LOG_UNCOND(PrintReceivedPacket(socket, packet, senderAddress));
    }
}

void
VideoStreamingExperiment::CheckThroughput()
{
    double kbs = (m_bytesTotal * 8.0) / 1000.0;
    m_bytesTotal = 0;

    std::ofstream out(m_csvFileName, std::ios::app);
    out << Simulator::Now().GetSeconds() << "," << kbs << "," << m_packetsReceived << ","
        << m_protocolName << "," << m_mobilityModel << std::endl;
    out.close();

    m_packetsReceived = 0;
    Simulator::Schedule(Seconds(1.0), &VideoStreamingExperiment::CheckThroughput, this);
}

Ptr<Socket>
VideoStreamingExperiment::SetupPacketReceive(Ipv4Address addr, Ptr<Node> node)
{
    TypeId tid = TypeId::LookupByName("ns3::UdpSocketFactory");
    Ptr<Socket> sink = Socket::CreateSocket(node, tid);
    InetSocketAddress local = InetSocketAddress(addr, m_port);
    sink->Bind(local);
    sink->SetRecvCallback(MakeCallback(&VideoStreamingExperiment::ReceivePacket, this));
    return sink;
}

void
VideoStreamingExperiment::PrintFlowMonitorStats()
{
    m_flowmon->CheckForLostPackets();
    auto stats = m_flowmon->GetFlowStats();
    auto classifier = DynamicCast<Ipv4FlowClassifier>(m_flowmonHelper.GetClassifier());

    double totalThroughput = 0.0;
    double totalDelay = 0.0;
    double totalJitter = 0.0;
    uint32_t totalTxPackets = 0;
    uint32_t totalRxPackets = 0;
    uint32_t totalLostPackets = 0;
    uint32_t flowCount = 0;

    std::cout << "\n=====================================================" << std::endl;
    std::cout << "  FlowMonitor Results: " << m_protocolName << " + " << m_mobilityModel
              << std::endl;
    std::cout << "=====================================================" << std::endl;

    for (auto& [flowId, flowStats] : stats)
    {
        auto fiveTuple = classifier->FindFlow(flowId);

        if (fiveTuple.destinationPort != m_port)
        {
            continue;
        }

        double throughput = 0.0;
        if (flowStats.timeLastRxPacket > flowStats.timeFirstTxPacket)
        {
            throughput = flowStats.rxBytes * 8.0 /
                         (flowStats.timeLastRxPacket - flowStats.timeFirstTxPacket).GetSeconds() /
                         1000.0;
        }

        double avgDelay = 0.0;
        if (flowStats.rxPackets > 0)
        {
            avgDelay = flowStats.delaySum.GetMilliSeconds() / (double)flowStats.rxPackets;
        }

        double avgJitter = 0.0;
        if (flowStats.rxPackets > 1)
        {
            avgJitter = flowStats.jitterSum.GetMilliSeconds() / (double)(flowStats.rxPackets - 1);
        }

        double pdr = 0.0;
        if (flowStats.txPackets > 0)
        {
            pdr = (double)flowStats.rxPackets / (double)flowStats.txPackets * 100.0;
        }

        std::cout << std::fixed << std::setprecision(2);
        std::cout << "\nFlow " << flowId << " (" << fiveTuple.sourceAddress << " -> "
                  << fiveTuple.destinationAddress << ")" << std::endl;
        std::cout << "  Tx Packets:   " << flowStats.txPackets << std::endl;
        std::cout << "  Rx Packets:   " << flowStats.rxPackets << std::endl;
        std::cout << "  Lost Packets: " << flowStats.lostPackets << std::endl;
        std::cout << "  Throughput:   " << throughput << " kbps" << std::endl;
        std::cout << "  Avg Delay:    " << avgDelay << " ms" << std::endl;
        std::cout << "  Avg Jitter:   " << avgJitter << " ms" << std::endl;
        std::cout << "  PDR:          " << pdr << " %" << std::endl;

        totalThroughput += throughput;
        totalDelay += avgDelay;
        totalJitter += avgJitter;
        totalTxPackets += flowStats.txPackets;
        totalRxPackets += flowStats.rxPackets;
        totalLostPackets += flowStats.lostPackets;
        flowCount++;
    }

    double overallPdr = 0.0;
    if (totalTxPackets > 0)
    {
        overallPdr = (double)totalRxPackets / (double)totalTxPackets * 100.0;
    }

    double avgThroughput = (flowCount > 0) ? totalThroughput / flowCount : 0.0;
    double avgDelayOverall = (flowCount > 0) ? totalDelay / flowCount : 0.0;
    double avgJitterOverall = (flowCount > 0) ? totalJitter / flowCount : 0.0;
    double packetLoss = (totalTxPackets > 0)
                            ? (double)(totalTxPackets - totalRxPackets) / totalTxPackets * 100.0
                            : 0.0;

    std::cout << "\n-----------------------------------------------------" << std::endl;
    std::cout << "  AGGREGATE RESULTS (" << flowCount << " flows)" << std::endl;
    std::cout << "-----------------------------------------------------" << std::endl;
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "  Total Tx Packets:    " << totalTxPackets << std::endl;
    std::cout << "  Total Rx Packets:    " << totalRxPackets << std::endl;
    std::cout << "  Total Lost Packets:  " << totalLostPackets << std::endl;
    std::cout << "  Avg Throughput/flow: " << avgThroughput << " kbps" << std::endl;
    std::cout << "  Total Throughput:    " << totalThroughput << " kbps" << std::endl;
    std::cout << "  Avg Delay:           " << avgDelayOverall << " ms" << std::endl;
    std::cout << "  Avg Jitter:          " << avgJitterOverall << " ms" << std::endl;
    std::cout << "  PDR:                 " << overallPdr << " %" << std::endl;
    std::cout << "  Packet Loss:         " << packetLoss << " %" << std::endl;
    std::cout << "=====================================================" << std::endl;

    bool fileExists = false;
    {
        std::ifstream check(m_summaryFileName);
        fileExists = check.good();
    }
    std::ofstream summary(m_summaryFileName, std::ios::app);
    if (!fileExists)
    {
        summary << "protocol,mobility,flows,tx_packets,rx_packets,lost_packets,"
                << "avg_throughput_kbps,total_throughput_kbps,avg_delay_ms,avg_jitter_ms,"
                << "pdr_percent,packet_loss_percent" << std::endl;
    }
    summary << m_protocolName << "," << m_mobilityModel << "," << flowCount << ","
            << totalTxPackets << "," << totalRxPackets << "," << totalLostPackets << ","
            << std::fixed << std::setprecision(2) << avgThroughput << "," << totalThroughput << ","
            << avgDelayOverall << "," << avgJitterOverall << "," << overallPdr << "," << packetLoss
            << std::endl;
    summary.close();
}

void
VideoStreamingExperiment::CommandSetup(int argc, char** argv)
{
    CommandLine cmd(__FILE__);
    cmd.AddValue("protocol", "Routing protocol (AODV, OLSR)", m_protocolName);
    cmd.AddValue("mobility", "Mobility model (GaussMarkov, RandomWaypoint)", m_mobilityModel);
    cmd.AddValue("nodes", "Number of nodes", m_nNodes);
    cmd.AddValue("sinks", "Number of sink nodes (source/sink pairs)", m_nSinks);
    cmd.AddValue("time", "Total simulation time (s)", m_totalTime);
    cmd.AddValue("warmup", "Warmup time before traffic starts (s)", m_warmupTime);
    cmd.AddValue("speed", "Mean node speed (m/s)", m_nodeSpeed);
    cmd.AddValue("area", "Simulation area side length (m)", m_areaSize);
    cmd.AddValue("alpha", "Gauss-Markov alpha parameter", m_alpha);
    cmd.AddValue("txp", "Transmit power (dBm)", m_txp);
    cmd.AddValue("csv", "Per-second CSV output filename", m_csvFileName);
    cmd.AddValue("summary", "Summary CSV output filename", m_summaryFileName);
    cmd.AddValue("traceMobility", "Enable mobility trace file", m_traceMobility);
    cmd.Parse(argc, argv);

    std::vector<std::string> allowedProtocols{"AODV", "OLSR"};
    if (std::find(allowedProtocols.begin(), allowedProtocols.end(), m_protocolName) ==
        allowedProtocols.end())
    {
        NS_FATAL_ERROR("Invalid protocol: " << m_protocolName << ". Use AODV or OLSR.");
    }

    std::vector<std::string> allowedMobility{"GaussMarkov", "RandomWaypoint"};
    if (std::find(allowedMobility.begin(), allowedMobility.end(), m_mobilityModel) ==
        allowedMobility.end())
    {
        NS_FATAL_ERROR("Invalid mobility: " << m_mobilityModel
                                             << ". Use GaussMarkov or RandomWaypoint.");
    }

    if (m_nSinks * 2 > m_nNodes)
    {
        NS_FATAL_ERROR("Need at least 2*sinks nodes. sinks=" << m_nSinks
                                                              << " nodes=" << m_nNodes);
    }
}

int
main(int argc, char* argv[])
{
    VideoStreamingExperiment experiment;
    experiment.CommandSetup(argc, argv);
    experiment.Run();
    return 0;
}

void
VideoStreamingExperiment::Run()
{
    Packet::EnablePrinting();

    std::ofstream out(m_csvFileName);
    out << "SimulationSecond,ReceiveRate_kbps,PacketsReceived,Protocol,Mobility" << std::endl;
    out.close();

    std::string phyMode("ErpOfdmRate54Mbps");
    std::string rate("1000000bps");

    Config::SetDefault("ns3::OnOffApplication::PacketSize", StringValue("1024"));
    Config::SetDefault("ns3::OnOffApplication::DataRate", StringValue(rate));
    Config::SetDefault("ns3::WifiRemoteStationManager::NonUnicastMode", StringValue(phyMode));

    NodeContainer adhocNodes;
    adhocNodes.Create(m_nNodes);

    WifiHelper wifi;
    wifi.SetStandard(WIFI_STANDARD_80211g);

    YansWifiPhyHelper wifiPhy;
    YansWifiChannelHelper wifiChannel;
    wifiChannel.SetPropagationDelay("ns3::ConstantSpeedPropagationDelayModel");
    wifiChannel.AddPropagationLoss("ns3::FriisPropagationLossModel");
    wifiPhy.SetChannel(wifiChannel.Create());

    WifiMacHelper wifiMac;
    wifi.SetRemoteStationManager("ns3::ConstantRateWifiManager",
                                 "DataMode",
                                 StringValue(phyMode),
                                 "ControlMode",
                                 StringValue(phyMode));

    wifiPhy.Set("TxPowerStart", DoubleValue(m_txp));
    wifiPhy.Set("TxPowerEnd", DoubleValue(m_txp));

    wifiMac.SetType("ns3::AdhocWifiMac");
    NetDeviceContainer adhocDevices = wifi.Install(wifiPhy, wifiMac, adhocNodes);

    MobilityHelper mobility;
    int64_t streamIndex = 0;

    if (m_mobilityModel == "GaussMarkov")
    {
        std::stringstream ssBounds;
        ssBounds << "ns3::UniformRandomVariable[Min=0.0|Max=" << m_areaSize << "]";

        std::stringstream ssSpeed;
        ssSpeed << "ns3::UniformRandomVariable[Min=" << m_nodeSpeed * 0.5 << "|Max="
                << m_nodeSpeed * 1.5 << "]";

        mobility.SetMobilityModel(
            "ns3::GaussMarkovMobilityModel",
            "Bounds",
            BoxValue(Box(0, m_areaSize, 0, m_areaSize, 0, 0)),
            "TimeStep",
            TimeValue(Seconds(1.0)),
            "Alpha",
            DoubleValue(m_alpha),
            "MeanVelocity",
            StringValue(ssSpeed.str()),
            "MeanDirection",
            StringValue("ns3::UniformRandomVariable[Min=0|Max=6.283185307]"),
            "MeanPitch",
            StringValue("ns3::ConstantRandomVariable[Constant=0.0]"),
            "NormalVelocity",
            StringValue("ns3::NormalRandomVariable[Mean=0.0|Variance=0.4|Bound=0.8]"),
            "NormalDirection",
            StringValue("ns3::NormalRandomVariable[Mean=0.0|Variance=0.2|Bound=0.4]"),
            "NormalPitch",
            StringValue("ns3::NormalRandomVariable[Mean=0.0|Variance=0.0|Bound=0.0]"));

        mobility.SetPositionAllocator("ns3::RandomRectanglePositionAllocator",
                                      "X",
                                      StringValue(ssBounds.str()),
                                      "Y",
                                      StringValue(ssBounds.str()));
    }
    else
    {
        ObjectFactory pos;
        pos.SetTypeId("ns3::RandomRectanglePositionAllocator");
        std::stringstream ssX, ssY;
        ssX << "ns3::UniformRandomVariable[Min=0.0|Max=" << m_areaSize << "]";
        ssY << "ns3::UniformRandomVariable[Min=0.0|Max=" << m_areaSize << "]";
        pos.Set("X", StringValue(ssX.str()));
        pos.Set("Y", StringValue(ssY.str()));

        Ptr<PositionAllocator> posAlloc = pos.Create()->GetObject<PositionAllocator>();
        streamIndex += posAlloc->AssignStreams(streamIndex);

        std::stringstream ssSpeed;
        ssSpeed << "ns3::UniformRandomVariable[Min=0.0|Max=" << m_nodeSpeed * 2.0 << "]";

        mobility.SetMobilityModel("ns3::RandomWaypointMobilityModel",
                                  "Speed",
                                  StringValue(ssSpeed.str()),
                                  "Pause",
                                  StringValue("ns3::ConstantRandomVariable[Constant=0]"),
                                  "PositionAllocator",
                                  PointerValue(posAlloc));
        mobility.SetPositionAllocator(posAlloc);
    }

    mobility.Install(adhocNodes);
    streamIndex += mobility.AssignStreams(adhocNodes, streamIndex);

    AodvHelper aodv;
    OlsrHelper olsr;
    Ipv4ListRoutingHelper list;
    InternetStackHelper internet;

    if (m_protocolName == "AODV")
    {
        list.Add(aodv, 100);
    }
    else
    {
        list.Add(olsr, 100);
    }
    internet.SetRoutingHelper(list);
    internet.Install(adhocNodes);

    Ipv4AddressHelper addressAdhoc;
    addressAdhoc.SetBase("10.1.1.0", "255.255.255.0");
    Ipv4InterfaceContainer adhocInterfaces = addressAdhoc.Assign(adhocDevices);

    OnOffHelper onoff("ns3::UdpSocketFactory", Address());
    onoff.SetAttribute("OnTime", StringValue("ns3::ConstantRandomVariable[Constant=1.0]"));
    onoff.SetAttribute("OffTime", StringValue("ns3::ConstantRandomVariable[Constant=0.0]"));

    for (int i = 0; i < m_nSinks; i++)
    {
        Ptr<Socket> sink =
            SetupPacketReceive(adhocInterfaces.GetAddress(i), adhocNodes.Get(i));

        AddressValue remoteAddress(InetSocketAddress(adhocInterfaces.GetAddress(i), m_port));
        onoff.SetAttribute("Remote", remoteAddress);

        Ptr<UniformRandomVariable> var = CreateObject<UniformRandomVariable>();
        ApplicationContainer temp = onoff.Install(adhocNodes.Get(i + m_nSinks));
        temp.Start(Seconds(var->GetValue(m_warmupTime, m_warmupTime + 1.0)));
        temp.Stop(Seconds(m_totalTime));
    }

    if (m_traceMobility)
    {
        AsciiTraceHelper ascii;
        std::string trName = m_protocolName + "_" + m_mobilityModel;
        MobilityHelper::EnableAsciiAll(ascii.CreateFileStream(trName + ".mob"));
    }

    m_flowmon = m_flowmonHelper.InstallAll();

    NS_LOG_UNCOND("Starting simulation: " << m_protocolName << " + " << m_mobilityModel);
    NS_LOG_UNCOND("Nodes: " << m_nNodes << ", Sinks: " << m_nSinks
                            << ", Area: " << m_areaSize << "x" << m_areaSize
                            << "m, Speed: " << m_nodeSpeed << " m/s");
    NS_LOG_UNCOND("Duration: " << m_totalTime << "s (warmup: " << m_warmupTime << "s)");
    if (m_mobilityModel == "GaussMarkov")
    {
        NS_LOG_UNCOND("Gauss-Markov Alpha: " << m_alpha);
    }

    CheckThroughput();

    Simulator::Stop(Seconds(m_totalTime));
    Simulator::Run();

    PrintFlowMonitorStats();

    std::string flowmonFile = m_protocolName + "_" + m_mobilityModel + ".flowmon";
    m_flowmon->SerializeToXmlFile(flowmonFile, true, true);

    Simulator::Destroy();
}

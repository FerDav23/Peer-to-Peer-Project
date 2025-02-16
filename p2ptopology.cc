#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/applications-module.h"
#include "ns3/netanim-module.h" 

using namespace ns3;

NS_LOG_COMPONENT_DEFINE ("P2PTopology");

int main (int argc, char *argv[])
{
    // Configure command line parameters
    CommandLine cmd;
    cmd.Parse (argc, argv);

    // Create nodes
    NodeContainer nodes;
    nodes.Create (4); // Create 4 nodes

    // Install the internet stack (must be done before assigning IPs)
    InternetStackHelper stack;
    stack.Install (nodes);

    // Create point-to-point links
    PointToPointHelper pointToPoint;
    pointToPoint.SetDeviceAttribute ("DataRate", StringValue ("5Mbps"));
    pointToPoint.SetChannelAttribute ("Delay", StringValue ("2ms"));

    // Install point-to-point devices and assign IP addresses
    NetDeviceContainer devices;
    Ipv4AddressHelper address;

    for (uint32_t i = 0; i < nodes.GetN (); ++i)
    {
        for (uint32_t j = i + 1; j < nodes.GetN (); ++j)
        {
            NodeContainer pair (nodes.Get (i), nodes.Get (j));
            NetDeviceContainer devicePair = pointToPoint.Install (pair);
            devices.Add (devicePair);

            std::ostringstream subnet;
            subnet << "10." << i << "." << j << ".0";

            address.SetBase (subnet.str ().c_str (), "255.255.255.0");
            address.Assign (devicePair);
        }
    }

    // Set up applications (e.g., UDP echo server and client)
    uint16_t port = 9; // Port number for applications

    // Install UDP Echo Server on node 0
    UdpEchoServerHelper echoServer (port);
    ApplicationContainer serverApps = echoServer.Install (nodes.Get (0));
    serverApps.Start (Seconds (1.0));
    serverApps.Stop (Seconds (10.0));

    // Install UDP Echo Client on node 1 to communicate with node 0
    UdpEchoClientHelper echoClient (Ipv4Address ("10.0.1.1"), port); // Adjust the IP address based on assigned addresses
    echoClient.SetAttribute ("MaxPackets", UintegerValue (1));
    echoClient.SetAttribute ("Interval", TimeValue (Seconds (1.0)));
    echoClient.SetAttribute ("PacketSize", UintegerValue (1024));

    ApplicationContainer clientApps = echoClient.Install (nodes.Get (1));
    clientApps.Start (Seconds (2.0));
    clientApps.Stop (Seconds (10.0));

    AnimationInterface anim ("p2p_network.xml"); 

    // Run simulation
    Simulator::Stop (Seconds (10.0));
    Simulator::Run ();
    Simulator::Destroy ();

    return 0;
}

#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/applications-module.h"
#include "ns3/netanim-module.h"

using namespace ns3;

NS_LOG_COMPONENT_DEFINE ("PeerToPeerNetwork");


// the following function works but wont identify which client
void LogPacketSent(Ptr<Socket> socket, uint32_t bytes)
{
    NS_LOG_INFO("At time " << Simulator::Now ().GetSeconds () << "s: Client sent " 
              << bytes << " bytes.");
}
//this is where things get fishy as only certain clients are seen to be accepting the packets so my theory is that somehow
// they are being dropped. Will have to look more into this tmrw 
void LogPacketReceived(Ptr<Socket> socket)
{
    NS_LOG_INFO("At time " << Simulator::Now ().GetSeconds () << "s: Server received packet.");
}

int main (int argc, char *argv[])
{
    // the logging aspect i wasnt 100 on so i also allocated the stuff we did in the tutorial to the main as well
    LogComponentEnable("UdpEchoClientApplication", LOG_LEVEL_INFO);
    LogComponentEnable("UdpEchoServerApplication", LOG_LEVEL_INFO);
    LogComponentEnable("PeerToPeerNetwork", LOG_LEVEL_INFO);

    NS_LOG_INFO("Creating Topology");

    // command lines for sim
    CommandLine cmd;
    cmd.Parse (argc, argv);

    // this is going to be the variable creater for the p2p network. starting with four nodes
    NodeContainer nodes;
    nodes.Create (4); 

    // this following part installs the TCP protocol on each node
    InternetStackHelper stack;
    stack.Install (nodes);

    // we now need to create links between the points, based on preset vals i found online
    PointToPointHelper pointToPoint;
    pointToPoint.SetDeviceAttribute ("DataRate", StringValue ("5Mbps"));
    pointToPoint.SetChannelAttribute ("Delay", StringValue ("2ms"));

    //the interconnection of all point to point subnets also based on the "p2p guide" vid i watched
    Ipv4AddressHelper address;
    NetDeviceContainer devices;
    std::vector<Ipv4InterfaceContainer> interfaces(nodes.GetN(), Ipv4InterfaceContainer());
    //needs to be unique for each node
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
            interfaces[i] = address.Assign (devicePair);
        }
    }

    // also want a udp echo server on each client in order to gain a response -> more accurate p2p behaviour
    uint16_t port = 9;
    UdpEchoServerHelper echoServer (port);
    ApplicationContainer serverApps;
    
    for (uint32_t i = 0; i < nodes.GetN (); ++i)
    {
        ApplicationContainer apps = echoServer.Install (nodes.Get (i));
        serverApps.Add (apps);
    }

    //simulation starts and stops for only 10sec
    serverApps.Start (Seconds (1.0)); 
    serverApps.Stop (Seconds (10.0)); 

    // echo client instalation below allows users to send packets to all other nodes in networks
    ApplicationContainer clientApps;
    for (uint32_t i = 0; i < nodes.GetN (); ++i)
    {
        for (uint32_t j = 0; j < nodes.GetN (); ++j)
        {
            if (i != j) 
            {
                //first we gotta derive the correct IP for each node
                Ptr<Ipv4> ipv4 = nodes.Get(j)->GetObject<Ipv4>();

                Ipv4Address peerAddress = ipv4->GetAddress(1, 0).GetLocal();

                Address peerAddr = InetSocketAddress(peerAddress, port);

                // then a socket needs to be formed for said clients
                Ptr<Socket> clientSocket = Socket::CreateSocket(nodes.Get(i), TypeId::LookupByName("ns3::UdpSocketFactory"));
            
                clientSocket->SetSendCallback(MakeCallback(&LogPacketSent)); //this seems to work initially until packets get dropped

                clientSocket->SetRecvCallback(MakeCallback(&LogPacketReceived));  //smthg is broken here as well

                // installs the echo application on each on each node
                UdpEchoClientHelper echoClient(peerAddress, port);
                echoClient.SetAttribute("MaxPackets", UintegerValue(1));
                echoClient.SetAttribute("Interval", TimeValue(Seconds(0.1)));
                echoClient.SetAttribute("PacketSize", UintegerValue(1024));
                ApplicationContainer apps = echoClient.Install(nodes.Get(i));
                clientApps.Add(apps);


            }
        }
    }


    //made it run short as i just wanted to see if it works at the start, it does not :(
    clientApps.Start(Seconds(1.5)); 
    clientApps.Stop(Seconds(9.0));  
    AnimationInterface anim ("p2p_peer_to_peer_network.xml");
    Simulator::Stop (Seconds (10.0));
    Simulator::Run ();
    Simulator::Destroy ();

    return 0;
}

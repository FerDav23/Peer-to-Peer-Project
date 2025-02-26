#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/csma-module.h"
#include "ns3/applications-module.h"
#include "ns3/netanim-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/bridge-module.h"
#include "ns3/traffic-control-module.h"
#include "ns3/mobility-module.h"
#include <cstdlib>
#include <ctime>
#include <set>
#include <iostream>

using namespace ns3;

// Enable logging component
NS_LOG_COMPONENT_DEFINE("P2P_Network_Visualization");

// ==============================
//  CUSTOM APPLICATION CLASS
// ==============================
class P2PApplication : public Application {
private:
    Ptr<Socket> m_socket;  // Socket for sending data
    std::vector<Address> m_peers;  // List of peers to send packets to
    bool m_running;  // Flag to check if application is running
    EventId m_sendEvent;  // Event to schedule packet transmissions

public:
    P2PApplication() : m_running(false) {}

    // Setup function to initialize socket and peer list
    void Setup(Ptr<Socket> socket, const std::vector<Address>& peers) {
        m_socket = socket;
        m_peers = peers;
    }

    // Function to send packets to all selected peers
    void SendPacket() {
        if (!m_running) return;  // Stop if application is not running
    
        Ptr<Packet> packet = Create<Packet>(512);  // Create a packet of 512 bytes
    
        if (m_peers.empty()) {
            NS_LOG_WARN("No peers available to send to.");
            return;
        }
    
        // Randomly choose a peer from the list to send to
        uint32_t index = rand() % m_peers.size();
        m_socket->SendTo(packet, 0, m_peers[index]);
    
        // Schedule next packet transmission with a random interval (0.5s to 1.5s)
        double nextInterval = 0.5 + ((rand() % 1000) / 1000.0);
        m_sendEvent = Simulator::Schedule(Seconds(nextInterval), &P2PApplication::SendPacket, this);
    }
    
    // Start function - called when the application is activated
    void StartApplication() override {
        m_running = true;
        m_socket->Bind();
    
        // Introduce a small random delay (between 0 to 1 second) before first transmission
        double initialDelay = (std::rand() % 1000) / 1000.0; // Random delay between 0 and 1 second
        m_sendEvent = Simulator::Schedule(Seconds(initialDelay), &P2PApplication::SendPacket, this);
    }
    

    // Stop function - called when the application is stopped
    void StopApplication() override {
        m_running = false;
        if (m_socket) {
            m_socket->Close();
        }
    }
};

// ==============================
//  MAIN FUNCTION
// ==============================
int main(int argc, char *argv[]) {
    ns3::PacketMetadata::Enable();
    LogComponentEnable("P2P_Network_Visualization", LOG_LEVEL_INFO);

    // Define the total number of nodes in the simulation
    const uint32_t peerNumber = 20;  
    const uint32_t numSenders = 4;  // Number of nodes that will send packets

    // Create nodes in the network
    NodeContainer nodes;
    nodes.Create(peerNumber);

    // Set mobility model for nodes (they remain stationary)
    MobilityHelper mobility;
    mobility.SetMobilityModel("ns3::ConstantPositionMobilityModel");
    mobility.Install(nodes);

    // Initialize random seed for generating random peer connections
    std::srand(std::time(0));

    // Store positions for visualization in NetAnim
    std::vector<Vector> nodePositions;
    
    // Assign random positions to nodes (for animation purposes)
    for (uint32_t i = 0; i < peerNumber; ++i) {
        double x = rand() % 101;  
        double y = rand() % 101;  
        Ptr<MobilityModel> mobilityModel = nodes.Get(i)->GetObject<MobilityModel>();
        mobilityModel->SetPosition(Vector(x, y, 0));
        nodePositions.push_back(Vector(x, y, 0));  
    }

    // Create CSMA (Ethernet-like) network
    CsmaHelper csma;
    csma.SetChannelAttribute("DataRate", StringValue("10Mbps"));
    csma.SetChannelAttribute("Delay", TimeValue(NanoSeconds(6560)));

    NetDeviceContainer devices = csma.Install(nodes);

    // Install Internet stack on all nodes
    InternetStackHelper stack;
    stack.Install(nodes);

    // Assign IP addresses to nodes
    Ipv4AddressHelper address;
    address.SetBase("10.1.1.0", "255.255.255.0");
    Ipv4InterfaceContainer interfaces = address.Assign(devices);

    // Select nodes that will act as senders
    std::vector<uint32_t> senderNodes;

    while (senderNodes.size() < numSenders) {
        uint32_t nodeIndex = rand() % peerNumber;
        if (std::find(senderNodes.begin(), senderNodes.end(), nodeIndex) == senderNodes.end()) {
            senderNodes.push_back(nodeIndex);
        }
    }

    // Create socket objects for each node
    Ptr<Socket> peers[peerNumber];
    Ptr<P2PApplication> apps[peerNumber];

    for (uint32_t i = 0; i < peerNumber; ++i) {
        peers[i] = Socket::CreateSocket(nodes.Get(i), UdpSocketFactory::GetTypeId());
    }

    // Set transmission start and stop times
    //double appStartTime = 1.0;  
    double appStopTime = 10.0;  

    // Assign applications to randomly selected sender nodes
    // Assign applications to randomly selected sender nodes
for (uint32_t i = 0; i < senderNodes.size(); ++i) {
    uint32_t senderIndex = senderNodes[i];

    // Randomly determine the number of receivers (at least 1, at most peerNumber-1)
    uint32_t numReceivers = 1 + (rand() % (peerNumber - 1));
    std::set<uint32_t> receivers;

    while (receivers.size() < numReceivers) {
        uint32_t receiverIndex = rand() % peerNumber;
        if (receiverIndex != senderIndex) {  // Avoid sending to self
            receivers.insert(receiverIndex);
        }
    }

    // Store selected receivers' IP addresses
    std::vector<Address> peerAddresses;
    for (uint32_t r : receivers) {
        peerAddresses.push_back(InetSocketAddress(interfaces.GetAddress(r), 8080));
    }

    // Create and configure the P2P application
    apps[senderIndex] = CreateObject<P2PApplication>();
    apps[senderIndex]->Setup(peers[senderIndex], peerAddresses);
    nodes.Get(senderIndex)->AddApplication(apps[senderIndex]);

    // Random start time between 1.0s and 1.5s
    double startTime = 1.0 + (rand() % 500) / 1000.0;
    apps[senderIndex]->SetStartTime(Seconds(startTime));

    // Debug Output: Show which peers this sender is communicating with
    std::cout << "Node " << senderIndex << " is sending packets to: ";
    for (const auto& addr : peerAddresses) {
        InetSocketAddress iaddr = InetSocketAddress::ConvertFrom(addr);
        std::cout << iaddr.GetIpv4() << " ";
    }
    std::cout << std::endl;
}


    Simulator::Schedule(Seconds(appStopTime), [&]() {
        for (uint32_t i = 0; i < senderNodes.size(); ++i) {
            apps[senderNodes[i]]->StopApplication();
        }
    });
    // Set simulation stop time
    //Simulator::Stop(Seconds(15.0));

    // Enable NetAnim visualization
    AnimationInterface anim("p2p_network_visual.xml");
    anim.EnablePacketMetadata(true);
    anim.EnableIpv4RouteTracking("routing.xml", Seconds(0), Seconds(15), Seconds(1));

    // Assign node positions in NetAnim
    for (uint32_t i = 0; i < peerNumber; ++i) {
        anim.SetConstantPosition(nodes.Get(i), nodePositions[i].x, nodePositions[i].y);
    }

    // Enable packet capture for debugging
    csma.EnablePcapAll("p2p_network_tracing");

    // Run the simulation
    Simulator::Run();
    Simulator::Destroy();

    return 0;
}

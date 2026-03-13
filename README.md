# Peer-to-Peer Network Simulation with DDoS Attack Analysis (NS-3)

## Abstract

This project examines how peer-to-peer (P2P) networks behave when subjected to simulated DDoS attacks, and how the network can address excessive power consumption and performance loss through prevention techniques. Using **ns-3** (Network Simulator 3), we apply attack mitigation concepts to improve performance metrics and reduce the impact of a simulated DDoS attack on the P2P system.

Key aspects that can be modeled and analyzed in the simulation include:

- **Network congestion** — how traffic load affects throughput and latency  
- **Node processing load** — how much work each peer must handle  
- **Power efficiency** — energy usage under normal and attack conditions  

From this data, we can study how to balance **security** and **efficient energy use** in a peer-to-peer network under a simulated DDoS attack.

---

## Repository Structure

The project contains three main ns-3 simulation scripts, each building on the previous one to model P2P behavior and support future DDoS and mitigation experiments.

| File | Description |
|------|-------------|
| `p2ptopology.cc` | Minimal P2P topology: 4 nodes, point-to-point links, single client–server flow |
| `calebsP2Pnet.cc` | Full mesh P2P: every node talks to every other via UDP echo; packet logging |
| `project.cc` | Larger P2P scenario with custom application, random traffic, and tracing/visualization |

---

## Code Overview

### 1. `p2ptopology.cc` — Base Topology

- **Purpose:** Establishes a simple P2P topology and one flow to validate the setup.
- **Topology:** 4 nodes connected in a **full mesh** with point-to-point links (5 Mbps, 2 ms delay). Each pair of nodes shares a distinct subnet (e.g. `10.0.1.0`, `10.1.2.0`).
- **Traffic:** One UDP Echo Server on node 0 and one UDP Echo Client on node 1 sending to node 0.
- **Output:** NetAnim XML file `p2p_network.xml` for visualization.

This script is the foundation for link and addressing setup used in the other simulations.

---

### 2. `calebsP2Pnet.cc` — Full Peer-to-Peer Mesh

- **Purpose:** Models true P2P behavior where **every node is both client and server** and can communicate with every other node.
- **Topology:** Same 4-node full mesh as above (point-to-point, 5 Mbps, 2 ms delay).
- **Applications:**  
  - A **UDP Echo Server** on every node (port 9).  
  - **UDP Echo Clients** on every node, each configured to talk to all other nodes (no self-traffic).
- **Logging:** Callbacks log packet sends and receives (`LogPacketSent`, `LogPacketReceived`) for debugging and for observing how traffic and potential congestion affect delivery.
- **Output:** NetAnim file `p2p_peer_to_peer_network.xml`.

This script is suitable for studying congestion and load when all peers are active; it can be extended with malicious or overload traffic to simulate DDoS.

---

### 3. `project.cc` — Custom P2P Application and Visualization

- **Purpose:** Simulates a larger P2P network with **custom traffic patterns** and supports analysis of congestion, load, and (when extended) attack and mitigation.
- **Topology:** **20 nodes** on a single **CSMA (Ethernet-like)** segment (10 Mbps, 6560 ns delay). Nodes have fixed positions for visualization.
- **Custom application (`P2PApplication`):**  
  - Each sender picks **random peers** and sends **512-byte UDP packets** at **random intervals** (0.5 s–1.5 s).  
  - 4 nodes are chosen as senders; each sender has a random set of receivers.  
  - Models irregular, many-to-many P2P traffic that can stress the network and nodes.
- **Outputs:**  
  - NetAnim: `p2p_network_visual.xml` (with packet metadata and IPv4 route tracking in `routing.xml`).  
  - **PCAP** traces: `p2p_network_tracing-*.pcap` for packet-level analysis.

This setup is intended for measuring performance metrics (throughput, delay, loss) and, with added attack and mitigation logic, for studying DDoS impact and mitigation in a P2P context.

---

## Building and Running (NS-3)

1. **Prerequisites:** Install [ns-3](https://www.nsnam.org/) and its dependencies.
2. **Copy or link** these `.cc` files into your ns-3 `scratch/` directory (or your preferred location and update `wscript`/build config).
3. **Build:** From the ns-3 root, run:
   ```bash
   ./ns3 build
   ```
4. **Run** (examples; adjust executable names to match your build):
   ```bash
   ./ns3 run p2ptopology
   ./ns3 run calebsP2Pnet
   ./ns3 run project
   ```
5. **Visualization:** Open the generated `.xml` files with [NetAnim](https://www.nsnam.org/wiki/NetAnim) to view topology and packet flow.

---

## Relation to the Abstract

- **Congestion and performance:** `calebsP2Pnet.cc` and `project.cc` generate multi-flow P2P traffic; metrics from logs and PCAPs can be used to study congestion and performance loss.
- **Node processing load:** Multiple senders and receivers in `project.cc` (and the full mesh in `calebsP2Pnet.cc`) model higher per-node load, which can be extended with CPU or energy models.
- **DDoS and mitigation:** The same scripts provide a base to add simulated attack traffic (e.g. extra nodes or applications flooding the network) and mitigation (rate limiting, filtering, topology changes), then compare metrics and power/energy to derive a balance between security and energy efficiency.

---

## License

See repository or project documentation for license information.

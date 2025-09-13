# Dataplane Router

**Author:** Ghita Maria
**Group:** 321 CC  

---

## Overview

This project implements a Dataplane Router, addressing routing and packet forwarding processes using IPv4, ARP protocols, and ICMP messages.  A particular focus of the implementation is the efficient route lookup using a Trie data structure to perform Longest Prefix Match (LPM).

---

## Implementation

### IPv4

- **Header Construction**:
  - Functions are provided for building IP headers.

- **Packet Processing Logic**:
  - The program differentiates processing based on the Ethernet 'type' field:
    - **IPv4 Packets (0x0800):**
      - IP checksum.
      - Checks if the destination IP is one of the router interfaces.
        - If so, and it s an ICMP Echo Request, sends an Echo Reply.
      - If TTL <= 1 replies with an ICMP Time Exceeded.
      - Otherwise, looks up the next hop using **Longest Prefix Match**.
        - If no match is found sends an ICMP Destination Unreachable.
        - If match is found:
          - Searches for the corresponding MAC address in the ARP table.
          - If MAC is present forwards the packet.
          - If not queues the packet and sends an ARP Request.

### ARP

- **ARP Replies**:
  - Updates the ARP table dynamically with the sender s IP-MAC mapping.
  - Sends out queued packets that were awaiting the MAC address.

- **ARP Requests**:
  - When receiving a request targeting the router it replies with an ARP Reply containing the interface s MAC address.
  - When a next hop MAC address is missing the router broadcasts an ARP Request to resolve it.

### ICMP Messages

- **Time Exceeded**:
  - Sent when TTL of a packet reaches zero.
- **Destination Unreachable**:
  - Sent when no route is found in the Trie.
- **Echo Reply**:
  - Sent in response to ICMP Echo Requests received on a router interface.

---

## Routing Table Optimization

### Trie-Based Longest Prefix Match (LPM)

- **Data Structure**:
  - A Trie (prefix tree) is constructed at startup from the routing table.
  - Each node represents a bit (0 or 1) from the IP prefix.

- **Insertion**:
  - The prefix and mask are parsed into bit-level representation.
  - Each route is inserted into the Trie along the corresponding bit path.

- **Lookup**:
  - For an incoming IP, the Trie is traversed bit by bit.
  - The search keeps track of the most specific (longest mask) match found so far.

---

## Features Implemented

- IPv4 Packet Processing
- ARP Protocol (Requests and Replies)
- ICMP Protocol (Echo Reply, Time Exceeded, Destination Unreachable)
- Efficient Route using **Trie-based LPM**

---

## Resources

- Trie implementation adapted for routing prefix matching based on the concept from:
  - [GeeksforGeeks: Trie Data Structure](https://www.geeksforgeeks.org/trie-insert-and-search/)

---

#include "protocols.h"
#include "queue.h"
#include "lib.h"

#include <string.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include "list.h"

/* Structura pentru tabela ARP*/
struct arp_table_entry *arp_table;
int arp_table_len;

struct arp_table_entry *get_arp_entry(uint32_t s_ip)
{
    for (int i = 0; i < arp_table_len; i++)
    {
        if (arp_table[i].ip == s_ip)
        {
            return &arp_table[i];
        }
    }
    return NULL;
}

/* Structura pentru tabela de rutare */
struct route_table_entry *route_table;
int route_table_len;

struct route_table_entry *get_best_route(uint32_t dest_ip)
{
    struct route_table_entry *best_route = NULL;
    uint32_t best_mask = 0;

    for (int i = 0; i < route_table_len; i++)
    {
        if ((dest_ip & route_table[i].mask) == route_table[i].prefix)
        {
            uint32_t mask = ntohl(route_table[i].mask);
            // Se alege ruta cu masca cea mai lunga
            if (mask > best_mask)
            {
                best_mask = mask;
                best_route = &route_table[i];
            }
        }
    }
    return best_route;
}

/*Functie pt a transmite mesaje ICMP */
void send_icmp_message(uint32_t dest_ip, uint32_t src_ip, uint8_t type, uint8_t code,
                       struct ether_hdr *eth_hdr, struct ip_hdr *ip_hdr, size_t interface)
{
    char buf[MAX_PACKET_LEN];
    struct ether_hdr *eth_hdr_out = (struct ether_hdr *)buf;
    struct ip_hdr *ip_hdr_out = (struct ip_hdr *)(buf + sizeof(struct ether_hdr));
    struct icmp_hdr *icmp_hdr = (struct icmp_hdr *)(buf + sizeof(struct ether_hdr) + sizeof(struct ip_hdr));

    // Ethernet header
    memcpy(eth_hdr_out->ethr_dhost, eth_hdr->ethr_shost, 6);
    memcpy(eth_hdr_out->ethr_shost, eth_hdr->ethr_dhost, 6);
    eth_hdr_out->ethr_type = htons(0x0800);

    // IP header
    ip_hdr_out->ver = 4;
    ip_hdr_out->ihl = 5;
    ip_hdr_out->tos = 0;
    ip_hdr_out->tot_len = htons(sizeof(struct ip_hdr) + sizeof(struct icmp_hdr));
    ip_hdr_out->id = htons(1);
    ip_hdr_out->frag = 0;
    ip_hdr_out->ttl = 64;
    ip_hdr_out->proto = IPPROTO_ICMP;
    ip_hdr_out->source_addr = src_ip;
    ip_hdr_out->dest_addr = dest_ip;
    ip_hdr_out->checksum = 0;
    ip_hdr_out->checksum = htons(checksum((uint16_t *)ip_hdr_out, ntohs(ip_hdr_out->tot_len)));

    // ICMP header
    icmp_hdr->mtype = type;
    icmp_hdr->mcode = code;
    icmp_hdr->check = 0;
    icmp_hdr->check = htons(checksum((uint16_t *)icmp_hdr, sizeof(struct icmp_hdr)));

    // Trimiterea pachetului
    // memcpy(buf, eth_hdr_out, sizeof(struct ether_hdr));
    // memcpy(buf + sizeof(struct ether_hdr), ip_hdr_out, sizeof(struct ip_hdr));
    send_to_link(sizeof(struct ether_hdr) + sizeof(struct ip_hdr) +
                     sizeof(struct icmp_hdr),
                 buf, interface);
}

int main(int argc, char *argv[])
{
    // setvbuf(stdout, NULL, _IONBF, 0);
    char buf[MAX_PACKET_LEN];

    // Do not modify this line
    init(argv + 2, argc - 2);

    route_table = malloc(sizeof(struct route_table_entry) * 100000);
    DIE(route_table == NULL, "memory route");
    route_table_len = read_rtable(argv[1], route_table);

    arp_table = malloc(sizeof(struct arp_table_entry) * 10000);
    DIE(arp_table == NULL, "memory arp");
    arp_table_len = parse_arp_table("arp_table.txt", arp_table);

    while (1)
    {
        size_t interface;
        size_t len;

        interface = recv_from_any_link(buf, &len);
        DIE(interface < 0, "recv_from_any_links");

        // TODO: Implement the router forwarding logic

        struct ether_hdr *eth_hdr = (struct ether_hdr *)buf;

        // unsigned char a[6];
        // memcpy(a, &eth_hdr->ethr_shost, 6);
        // printf("%02X:%02X:%02X:%02X:%02X:%02X\n", a[0], a[1], a[2], a[3], a[4], a[5]);
        // memcpy(a, &eth_hdr->ethr_dhost, 6);
        // printf("%02X:%02X:%02X:%02X:%02X:%02X\n", a[0], a[1], a[2], a[3], a[4], a[5]);
        // memcpy(a, &eth_hdr->ethr_type, 2);
        // printf("%02X:%02X\n", a[0], a[1]);

        if (ntohs(eth_hdr->ethr_type) == 0x0800)
        {
            struct ip_hdr *ip_hdr = (struct ip_hdr *)(buf + sizeof(struct ether_hdr));

            int old_checksum = ip_hdr->checksum;
            ip_hdr->checksum = 0;
            int new_checksum = htons(checksum((uint16_t *)ip_hdr, ntohs(ip_hdr->tot_len)));
            // printf("Checksum: %d\n", new_checksum);
            // printf("Checksum: %d\n", old_checksum);
            if (old_checksum != new_checksum)
            {
                printf("Pachet corupt");
                continue;
            }

            uint32_t router_ip = inet_addr(get_interface_ip(interface));
            if (router_ip == ip_hdr->dest_addr)
            {
                struct icmp_hdr *icmp_hdr = (struct icmp_hdr *)(buf + sizeof(struct ether_hdr) + sizeof(struct ip_hdr));
                if (icmp_hdr->mtype == 8)
                    send_icmp_message(ip_hdr->source_addr, ip_hdr->dest_addr, 0, 0, eth_hdr, ip_hdr, interface);
                continue;
            }

            if (ip_hdr->ttl == 0 || ip_hdr->ttl == 1)
            {
                send_icmp_message(ip_hdr->source_addr, router_ip, 11, 0, eth_hdr, ip_hdr, interface);
                continue;
            }

            ip_hdr->ttl--;

            struct route_table_entry *best_route = get_best_route(ip_hdr->dest_addr);

            // unsigned char a[4];
            // memcpy(a, &best_route->prefix, 4);
            // printf("%d.%d.%d.%d ", a[0], a[1], a[2], a[3]);
            // memcpy(a, &best_route->next_hop, 4);
            // printf("%d.%d.%d.%d ", a[0], a[1], a[2], a[3]);
            // memcpy(a, &best_route->mask, 4);
            // printf("%d.%d.%d.%d ", a[0], a[1], a[2], a[3]);
            // printf("%d\n", best_route->interface);

            if (best_route == NULL)
            {
                send_icmp_message(ip_hdr->source_addr, router_ip, 3, 0, eth_hdr, ip_hdr, interface);
                continue;
            }
            // printf("Checksum: %d\n", ip_hdr->checksum);

            ip_hdr->checksum = htons(checksum((uint16_t *)ip_hdr, ntohs(ip_hdr->tot_len)));

            // printf("Checksum: %d\n", ip_hdr->checksum);

            struct arp_table_entry *arp_entry = get_arp_entry(best_route->next_hop);

            // unsigned char a[6];
            // memcpy(a, &arp_entry->ip, 4);
            // printf("%d.%d.%d.%d\n", a[0], a[1], a[2], a[3]);

            // memcpy(a, &arp_entry->mac, 6);
            // printf("%02X:%02X:%02X:%02X:%02X:%02X\n", a[0], a[1], a[2], a[3], a[4], a[5]);

            if (arp_entry == NULL)
                continue;

            get_interface_mac(best_route->interface, eth_hdr->ethr_shost);
            memcpy(eth_hdr->ethr_dhost, arp_entry->mac, 6);

            // unsigned char a[6];
            // memcpy(a, &eth_hdr->ethr_shost, 6);
            // printf("%02X:%02X:%02X:%02X:%02X:%02X\n", a[0], a[1], a[2], a[3], a[4], a[5]);
            // memcpy(a, &eth_hdr->ethr_dhost, 6);
            // printf("%02X:%02X:%02X:%02X:%02X:%02X\n", a[0], a[1], a[2], a[3], a[4], a[5]);
            // memcpy(a, &eth_hdr->ethr_type, 2);
            // printf("%02X:%02X\n", a[0], a[1]);

            // for (int i = 0; i < arp_table_len; i++)
            // {
            // 	if (arp_table[i].ip == best_route->next_hop)
            // 	{
            // 		memcpy(eth_hdr->ethr_dhost, arp_table[i].mac, 6);
            // 		break;
            // 	}
            // }
            // memcpy(eth_hdr->ethr_dhost, arp_entry->mac, 6);

            // send_to_link(best_route->interface, buf, len);
            memcpy(buf, eth_hdr, sizeof(struct ether_hdr));
            memcpy(buf + sizeof(struct ether_hdr), ip_hdr, sizeof(struct ip_hdr));
            send_to_link(len, buf, best_route->interface);
        }

        /* Note that packets received are in network order,
            any header field which has more than 1 byte will need to be conerted to
            host order. For example, ntohs(eth_hdr->ether_type). The oposite is needed when
            sending a packet on the link, */
    }
}

#include <arpa/inet.h>
#include <iostream>
#include <cstring>
#include <sys/socket.h>
#include <unistd.h>
#include "protocol.hpp"

int main() 
{
    int in_fd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in in_addr = {0};
    in_addr.sin_family = AF_INET;
    in_addr.sin_port = htons(47010);
    in_addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    bind(in_fd, (struct sockaddr *)&in_addr, sizeof(in_addr));
    int out_fd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in relay = {0};
    relay.sin_family = AF_INET;
    relay.sin_port = htons(47001);
    relay.sin_addr.s_addr = inet_addr("127.0.0.1");
    HarnessFrame prev_frame;
    bool has_prev = false;
    for (;;) 
    {
        HarnessFrame current_frame;
        ssize_t n = recvfrom(in_fd, &current_frame, sizeof(current_frame), 0, NULL, NULL);
        if (n != sizeof(HarnessFrame)) continue;
        uint32_t host_seq = ntohl(current_frame.seq);
        // Modulo 15 logic: 14 out of 15 packets get the full piggyback redundancy.
        if (has_prev && (host_seq % 15 != 0)) 
        {
            FullPacket pkt;
            pkt.seq = current_frame.seq;
            memcpy(pkt.current, current_frame.payload, 160);
            memcpy(pkt.previous, prev_frame.payload, 160);
            sendto(out_fd, &pkt, sizeof(pkt), 0, (struct sockaddr *)&relay, sizeof(relay));
        }
        else 
        {
            HalfPacket pkt;
            pkt.seq = current_frame.seq;
            memcpy(pkt.current, current_frame.payload, 160);
            sendto(out_fd, &pkt, sizeof(pkt), 0, (struct sockaddr *)&relay, sizeof(relay));
        }

        prev_frame = current_frame;
        has_prev = true;
    }
    return 0;
}
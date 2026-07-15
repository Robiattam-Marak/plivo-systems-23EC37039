#include <iostream>
#include <map>
#include <mutex>
#include <thread>
#include <chrono>
#include <cstring>
#include <cstdlib>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#include <condition_variable>
#include "protocol.hpp"
std::map<uint32_t, HarnessFrame> jitter_buffer;
std::mutex buffer_mutex;
std::condition_variable cv; 
void playout_thread(int out_fd, sockaddr_in player_addr, double t0_sec, int delay_ms) 
{
    uint32_t next_seq = 0;
    auto t0_duration = std::chrono::duration<double>(t0_sec);
    auto system_t0 = std::chrono::system_clock::time_point(
        std::chrono::duration_cast<std::chrono::system_clock::duration>(t0_duration)
    );
    auto steady_t0 = std::chrono::steady_clock::now() + (system_t0 - std::chrono::system_clock::now());
    auto delay_offset = std::chrono::milliseconds(delay_ms);
    while (true) 
    {
        auto deadline = steady_t0 + delay_offset + std::chrono::milliseconds(next_seq * 20);  
        std::unique_lock<std::mutex> lock(buffer_mutex);
        cv.wait_until(lock, deadline, [&]{ return jitter_buffer.count(next_seq) > 0; });
        if (jitter_buffer.count(next_seq)) 
        {
            sendto(out_fd, &jitter_buffer[next_seq], sizeof(HarnessFrame), 0, 
                   (struct sockaddr *)&player_addr, sizeof(player_addr));
            
            jitter_buffer.erase(next_seq);
        }
        next_seq++;
    }
}

int main() 
{
    const char* t0_str = std::getenv("T0");
    const char* delay_str = std::getenv("DELAY_MS");
    if (!t0_str || !delay_str) return 1;    
    double t0 = std::stod(t0_str);
    int delay_ms = std::stoi(delay_str);
    int in_fd = socket(AF_INET, SOCK_DGRAM, 0);
    sockaddr_in in_addr = {0};
    in_addr.sin_family = AF_INET;
    in_addr.sin_port = htons(47002);
    in_addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    bind(in_fd, (struct sockaddr *)&in_addr, sizeof(in_addr));
    int out_fd = socket(AF_INET, SOCK_DGRAM, 0);
    sockaddr_in player = {0};
    player.sin_family = AF_INET;
    player.sin_port = htons(47020);
    player.sin_addr.s_addr = inet_addr("127.0.0.1");
    std::thread player_th(playout_thread, out_fd, player, t0, delay_ms);
    player_th.detach();
    uint8_t buffer[1024];
    while (true) 
    {
        ssize_t n = recvfrom(in_fd, buffer, sizeof(buffer), 0, nullptr, nullptr);    
        std::lock_guard<std::mutex> lock(buffer_mutex);
        if (n == sizeof(FullPacket)) 
        {
            FullPacket* pkt = (FullPacket*)buffer;
            uint32_t seq = ntohl(pkt->seq);    
            HarnessFrame curr;
            curr.seq = pkt->seq;
            memcpy(curr.payload, pkt->current, 160);
            jitter_buffer[seq] = curr;
            HarnessFrame prev;
            prev.seq = htonl(seq - 1);
            memcpy(prev.payload, pkt->previous, 160);
            if (!jitter_buffer.count(seq - 1)) 
            {
                jitter_buffer[seq - 1] = prev;
            }
            
            cv.notify_one(); 
        }
        else if (n == sizeof(HalfPacket)) 
        {
            HalfPacket* pkt = (HalfPacket*)buffer;
            uint32_t seq = ntohl(pkt->seq);    
            HarnessFrame curr;
            curr.seq = pkt->seq;
            memcpy(curr.payload, pkt->current, 160);
            jitter_buffer[seq] = curr;
            cv.notify_one(); 
        }
    }
    return 0;
}
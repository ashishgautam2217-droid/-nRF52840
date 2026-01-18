#include <iostream>
#include <cstring>
#include <cstdlib>
#include <ctime>
#include <thread>
#include <chrono>

/* ================= CONFIG ================= */
#define MAX_PAYLOAD_SIZE 32
#define MAX_RETRY        3
#define BROADCAST_ADDR   0xFF

/* ================= FRAME DEFINITIONS ================= */
enum FrameType {
    FRAME_DATA = 1,
    FRAME_ACK  = 2
};

struct MacFrame {
    uint8_t src;
    uint8_t dest;
    uint8_t type;
    uint8_t seq;
    uint8_t len;
    uint8_t payload[MAX_PAYLOAD_SIZE];
};

/* ================= MOCK RADIO (SIMULATION) ================= */
static uint8_t last_seq = 0;

bool radio_channel_idle() {
    return (rand() % 100) > 20;   // 80% chance channel is free
}

void radio_send(MacFrame &frame) {
    std::cout << "[RADIO] TX | Src: "
              << (int)frame.src
              << " Dest: " << (int)frame.dest
              << " Seq: " << (int)frame.seq << std::endl;
    last_seq = frame.seq;
}

bool radio_wait_for_ack(uint8_t seq) {
    return ((rand() % 100) > 10) && (seq == last_seq); // 90% ACK success
}

/* ================= MAC LAYER ================= */
class MACLayer {
private:
    uint8_t nodeAddr;
    uint8_t seqCounter;

public:
    void init(uint8_t addr) {
        nodeAddr = addr;
        seqCounter = 0;
    }

    bool send(MacFrame &frame) {
        frame.src = nodeAddr;
        frame.seq = seqCounter++;

        for (int retry = 0; retry < MAX_RETRY; retry++) {
            if (radio_channel_idle()) {
                radio_send(frame);

                if (frame.dest == BROADCAST_ADDR)
                    return true;

                if (radio_wait_for_ack(frame.seq))
                    return true;
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        return false;
    }
};

/* ================= NETWORK LAYER ================= */
class NetworkLayer {
private:
    MACLayer mac;

public:
    void init(uint8_t addr) {
        mac.init(addr);
    }

    bool send(uint8_t dest, uint8_t *data, uint8_t len) {
        MacFrame frame{};
        frame.dest = dest;
        frame.type = FRAME_DATA;
        frame.len  = len;
        memcpy(frame.payload, data, len);

        return mac.send(frame);
    }
};

/* ================= APPLICATION API ================= */
class WirelessAPI {
private:
    NetworkLayer net;

public:
    void init(uint8_t addr) {
        net.init(addr);
    }

    bool send(uint8_t dest, uint8_t *data, uint8_t len) {
        return net.send(dest, data, len);
    }
};

/* ================= DEMO APPLICATION ================= */
int main() {
    srand(time(NULL));

    WirelessAPI node;
    node.init(1);   // Node address

    uint8_t message[] = "Hello Custom Protocol";

    while (true) {
        bool status = node.send(2, message, sizeof(message));
        std::cout << "[APP] Send Status: "
                  << (status ? "SUCCESS" : "FAILED")
                  << std::endl << std::endl;

        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
}

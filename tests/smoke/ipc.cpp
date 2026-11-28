#include <cstdio>
#include <thread>
#include <sys/neutrino.h>
#include <unistd.h>

int main() {
    // Bound the entire probe, including a blocked send, receive or join.
    alarm(5);
    int channel = ChannelCreate(_NTO_CHF_PRIVATE);
    if (channel == -1) {
        std::perror("ChannelCreate");
        return 1;
    }
    int connection = ConnectAttach(0, getpid(), channel, _NTO_SIDE_CHANNEL, 0);
    if (connection == -1) {
        std::perror("ConnectAttach");
        ChannelDestroy(channel);
        return 1;
    }
    bool replied = false;
    std::thread server([&] {
        int request = 0;
        rcvid_t id = MsgReceive(channel, &request, sizeof(request), nullptr);
        if (id > 0 && request == 41) {
            int response = request + 1;
            replied = MsgReply(id, 0, &response, sizeof(response)) == 0;
        }
    });
    int request = 41;
    int response = 0;
    int status = MsgSend(connection, &request, sizeof(request), &response, sizeof(response));
    server.join();
    ConnectDetach(connection);
    ChannelDestroy(channel);
    alarm(0);
    if (status == 0 && replied && response == 42) {
        std::puts("QNX IPC: send/receive/reply OK");
        return 0;
    }
    std::fputs("QNX IPC round trip failed\n", stderr);
    return 1;
}

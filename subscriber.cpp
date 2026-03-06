#include <iostream>
#include <string>
#include <vector>
#include <cstring>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

using namespace std;

int main(int argc, char *argv[]) {
    if (argc < 4) {
        cerr << "Usage: ./subscriber <broker_ip> <port> <topic1> [topic2 ...]\n";
        return 1;
    }

    string brokerIP = argv[1];
    int port = stoi(argv[2]);

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) { cerr << "Socket creation failed\n"; return 1; }

    sockaddr_in brokerAddr{};
    brokerAddr.sin_family = AF_INET;
    brokerAddr.sin_port = htons(port);
    inet_pton(AF_INET, brokerIP.c_str(), &brokerAddr.sin_addr);

    if (connect(sock, (struct sockaddr*)&brokerAddr, sizeof(brokerAddr)) < 0) {
        cerr << "Connection to broker failed\n"; return 1;
    }

    // Subscribe to all topics from command-line
    for (int i = 3; i < argc; ++i) {
        string subCmd = "SUBSCRIBE " + string(argv[i]) + "\n";
        send(sock, subCmd.c_str(), subCmd.length(), 0);
    }

    cout << "Subscribed. Waiting for messages...\n";

    char buffer[1024];
    while (true) {
        memset(buffer, 0, sizeof(buffer));
        int bytesRead = recv(sock, buffer, sizeof(buffer) - 1, 0);
        if (bytesRead <= 0) break;

        string msg(buffer);
        if (!msg.empty() && msg.back() == '\n') msg.pop_back();

        cout << msg << endl;
    }

    close(sock);
    return 0;
}
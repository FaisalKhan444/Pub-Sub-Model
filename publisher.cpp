#include <iostream>
#include <string>
#include <cstring>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

using namespace std;

int main(int argc, char *argv[]) {
    if (argc != 3) {
        cerr << "Usage: ./publisher <broker_ip> <port>\n";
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

    cout << "Connected to broker. Type 'quit' to exit.\n";

    while (true) {
        string topic, message;
        cout << "Enter topic: ";
        getline(cin, topic);
        if (topic == "quit") break;

        cout << "Enter message: ";
        getline(cin, message);
        if (message == "quit") break;

        string fullMessage = "PUBLISH " + topic + " " + message + "\n";
        send(sock, fullMessage.c_str(), fullMessage.length(), 0);
    }

    close(sock);
    return 0;
}
#include <iostream>
#include <string>
#include <thread>
#include <vector>
#include <map>
#include <mutex>
#include <algorithm>
#include <cstring>
#include <unistd.h>
#include <netinet/in.h>
#include <sys/socket.h>

using namespace std;

// Shared subscription map: topic -> list of subscriber sockets
map<string, vector<int>> subscriptions;
mutex mtx; // Protects access to subscriptions

// Helper function: send a message to a client socket
void sendMessage(int clientSocket, const string &msg) {
    send(clientSocket, msg.c_str(), msg.length(), 0);
}

// Function to handle one client (publisher or subscriber)
void handleClient(int clientSocket) {
    char buffer[1024];

    while (true) {
        memset(buffer, 0, sizeof(buffer)); // Clear buffer
        int bytesRead = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);

        if (bytesRead <= 0) break; // Client disconnected

        string command(buffer);
        // Remove newline character if present
        if (!command.empty() && command.back() == '\n') command.pop_back();

        // Check command type
        if (command.rfind("SUBSCRIBE ", 0) == 0) {
            string topic = command.substr(10); // Extract topic name
            lock_guard<mutex> lock(mtx);
            subscriptions[topic].push_back(clientSocket);
            cout << "Client subscribed to topic: " << topic << endl;

        } else if (command.rfind("PUBLISH ", 0) == 0) {
            size_t firstSpace = command.find(' ', 8);
            if (firstSpace != string::npos) {
                string topic = command.substr(8, firstSpace - 8);
                string message = command.substr(firstSpace + 1);

                lock_guard<mutex> lock(mtx);
                if (subscriptions.find(topic) != subscriptions.end()) {
                    for (int subSock : subscriptions[topic]) {
                        string fullMessage = "MESSAGE " + topic + " " + message + "\n";
                        sendMessage(subSock, fullMessage);
                    }
                }
                cout << "Published to topic " << topic << ": " << message << endl;
            }
        } else {
            cout << "Unknown command from client: " << command << endl;
        }
    }

    // Cleanup: remove client from all subscriptions
    lock_guard<mutex> lock(mtx);
    for (auto &entry : subscriptions) {
        auto &vec = entry.second;
        vec.erase(remove(vec.begin(), vec.end(), clientSocket), vec.end());
    }

    close(clientSocket);
    cout << "Client disconnected and cleaned up." << endl;
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        cerr << "Usage: ./broker <port>" << endl;
        return 1;
    }

    int port = stoi(argv[1]);

    int serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket < 0) { cerr << "Socket creation failed\n"; return 1; }

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(port);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSocket, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
        cerr << "Bind failed\n"; return 1;
    }

    listen(serverSocket, 10);
    cout << "Broker listening on port " << port << "..." << endl;

    while (true) {
        int clientSocket = accept(serverSocket, nullptr, nullptr);
        if (clientSocket < 0) continue;

        cout << "New client connected." << endl;
        thread(handleClient, clientSocket).detach(); // Handle each client in a separate thread
    }

    close(serverSocket);
    return 0;
}
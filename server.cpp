//adding the libraries and our defined header files
#include "crypto.h"
#include "server_utils.h"
#include "file_utils.h"
#include <iostream>
#include <thread>
#include <winsock2.h>
#include <windows.h>
#include <iomanip>

using namespace std;

#pragma comment(lib, "ws2_32.lib")

#define PORT 8080

ServerUtils serverUtils;
PostQuantumCrypto crypto(101);


void setConsoleColor(WORD color) {
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    SetConsoleTextAttribute(hConsole, color);
}

void printBanner() {
    setConsoleColor(11); 
cout << "\033[1;36m" << R"(

  _____  _    _           _____ ______             _____ 
 |  __ \| |  | |   /\    / ____|  ____|           / ____|
 | |__) | |__| |  /  \  | (___ | |__             | |     
 |  ___/|  __  | / /\ \  \___ \|  __|            | |     
 | |    | |  | |/ ____ \ ____) | |____           | |____ 
 |_|    |_|  |_/_/    \_\_____/|______|           \_____|
                                         ______          
                                        |______|         
)" << "\033[0m\n";

    setConsoleColor(14); // Yellow
    cout << "<<<<< Welcome to the PHASE_C Chat Server >>>>>\n" << endl;
    setConsoleColor(7); // Default
}

void printClientConnected(const string &clientName) {
    setConsoleColor(10); // Green
    cout << "[+] New Client Connected: " << clientName << endl;
    setConsoleColor(7);
}

void printClientDisconnected(const string &clientName) {
    setConsoleColor(12); // Red
    cout << "[-] Client Disconnected: " << clientName << endl;
    setConsoleColor(7);
}

void printMessageReceived(const string &clientName, const string &message) {
    setConsoleColor(9); // Blue
    cout << "[" << clientName << "]: " << message << endl;
    setConsoleColor(7);
}

void printServerRunning(int port) {
    setConsoleColor(11); // Cyan
    cout << "Server is running on port: ";
    setConsoleColor(14); // Yellow
    cout << port << endl;
    setConsoleColor(7);
}

void printDivider() {
    setConsoleColor(8); // Gray
    cout << "------------------------------------------------------------" << endl;
    setConsoleColor(7);
}
void handleClient(SOCKET clientSocket) {
    char buffer[1024];
    int bytesReceived;

    while (true) {
        memset(buffer, 0, sizeof(buffer));
        bytesReceived = recv(clientSocket, buffer, sizeof(buffer), 0);

        // 1. Handle Disconnection
        if (bytesReceived <= 0) {
            string clientName = serverUtils.getClientName(clientSocket);
            printClientDisconnected(clientName);
            serverUtils.removeClient(clientSocket);
            closesocket(clientSocket);
            break;
        }

        string message(buffer);
        string clientName = serverUtils.getClientName(clientSocket);
        printMessageReceived(clientName, message);

        FileUtils::appendToFile("chat_history.txt", clientName + ": " + message);

        // 2. Handle /whisper Command (with Trie Autocomplete)
        if (message.rfind("/whisper", 0) == 0) { 
            // Format: /whisper TargetName Message
            size_t firstSpace = message.find(' ');
            size_t secondSpace = message.find(' ', firstSpace + 1);

            if (firstSpace != string::npos && secondSpace != string::npos) {
                string targetName = message.substr(firstSpace + 1, secondSpace - firstSpace - 1);
                string privateMsg = message.substr(secondSpace + 1);
                
                bool userFound = false;
                SOCKET targetSocket = INVALID_SOCKET;

                // Search for exact user match
                {
                    lock_guard<mutex> lock(serverUtils.getClientMutex());
                    for (auto &[sock, name] : serverUtils.getClientNames()) {
                        if (name == targetName) {
                            targetSocket = sock;
                            userFound = true;
                            break;
                        }
                    }
                }

                if (userFound) {
                    // Send private message to Target
                    string formattedMsg = "[Whisper from " + clientName + "]: " + privateMsg;
                    send(targetSocket, formattedMsg.c_str(), formattedMsg.length(), 0);
                    
                    // Send confirmation to Sender
                    string confirmation = "[You whispered to " + targetName + "]: " + privateMsg;
                    send(clientSocket, confirmation.c_str(), confirmation.length(), 0);
                } else {
                    // User not found? Use TRIE for Suggestions
                    vector<string> suggestions = serverUtils.searchUsers(targetName);
                    
                    string errorMsg = "User '" + targetName + "' not found.";
                    if (!suggestions.empty()) {
                        errorMsg += " Did you mean: ";
                        for (size_t i = 0; i < suggestions.size(); i++) {
                            errorMsg += suggestions[i] + (i < suggestions.size() - 1 ? ", " : "?");
                        }
                    }
                    send(clientSocket, errorMsg.c_str(), errorMsg.length(), 0);
                }
            } else {
                string usage = "Usage: /whisper <name> <message>";
                send(clientSocket, usage.c_str(), usage.length(), 0);
            }
        } 
        // 3. Handle Standard Broadcast (Global Chat)
        else {
            // FIX: Add the sender's name to the message
            string broadcastMsg = "[" + clientName + "]: " + message;

            lock_guard<mutex> lock(serverUtils.getClientMutex());
            for (auto &[socket, _] : serverUtils.getClientNames()) {
                if (socket != clientSocket) {
                    // Send the formatted message with name included
                    send(socket, broadcastMsg.c_str(), broadcastMsg.length(), 0);
                }
            }
        }
    }
}


int main() {
    printBanner();
    
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        cerr << "WSAStartup failed!" << endl;
        return 1;
    }
    // create a socket
    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket == INVALID_SOCKET) {
        cerr << "Failed to create socket." << endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddr = {AF_INET, htons(PORT), INADDR_ANY};

    if (bind(serverSocket, (sockaddr *)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        cerr << "Bind failed!" << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }
    // server listeining for the sockets
    if (listen(serverSocket, SOMAXCONN) == SOCKET_ERROR) {
        cerr << "Listen failed!" << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    crypto.generateKeys(3);
    printServerRunning(PORT);

    while (true) {
        sockaddr_in clientAddr;
        int clientSize = sizeof(clientAddr);
        SOCKET clientSocket = accept(serverSocket, (sockaddr *)&clientAddr, &clientSize);

        if (clientSocket == INVALID_SOCKET) {
            cerr << "Accept failed!" << endl;
            continue;
        }

        char clientName[50] = {0};
        recv(clientSocket, clientName, sizeof(clientName), 0);
        serverUtils.registerClient(clientSocket, clientName);

        printClientConnected(clientName);
        printDivider();

        thread(handleClient, clientSocket).detach();
    }

    closesocket(serverSocket);
    WSACleanup();
    return 0;
}

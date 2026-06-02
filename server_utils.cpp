#include "server_utils.h"

void ServerUtils::registerClient(SOCKET clientSocket, const std::string &name) {
    std::lock_guard<std::mutex> lock(clientMutex);
    clientNames[clientSocket] = name;
    userTrie.insert(name); // Insert into Trie
}

std::string ServerUtils::getClientName(SOCKET clientSocket) {
    std::lock_guard<std::mutex> lock(clientMutex);
    return clientNames[clientSocket];
}

void ServerUtils::removeClient(SOCKET clientSocket) {
    std::lock_guard<std::mutex> lock(clientMutex);
    
    // Check if client exists before removing to avoid errors
    if (clientNames.find(clientSocket) != clientNames.end()) {
        std::string name = clientNames[clientSocket];
        userTrie.remove(name); // Remove from Trie
        clientNames.erase(clientSocket); // Remove from Map
    }
}

// New function: Thread-safe autocomplete search
std::vector<std::string> ServerUtils::searchUsers(const std::string &prefix) {
    std::lock_guard<std::mutex> lock(clientMutex);
    return userTrie.autocomplete(prefix);
}

std::unordered_map<SOCKET, std::string> &ServerUtils::getClientNames() {
    return clientNames;
}

std::mutex &ServerUtils::getClientMutex() {
    return clientMutex;
}
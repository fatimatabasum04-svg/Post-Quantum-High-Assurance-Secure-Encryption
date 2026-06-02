#ifndef SERVER_UTILS_H
#define SERVER_UTILS_H

#include <string>
#include <unordered_map>
#include <vector>
#include <winsock2.h>
#include <mutex>
#include "trie.h" // Include the new Trie header

class ServerUtils {
private:
    std::unordered_map<SOCKET, std::string> clientNames;
    Trie userTrie; // The Trie data structure for efficient lookup
    std::mutex clientMutex;

public:
    void registerClient(SOCKET clientSocket, const std::string &name);
    std::string getClientName(SOCKET clientSocket);
    void removeClient(SOCKET clientSocket);
    
    // New function to utilize the Trie
    std::vector<std::string> searchUsers(const std::string &prefix);

    std::unordered_map<SOCKET, std::string> &getClientNames();
    std::mutex &getClientMutex();
};

#endif
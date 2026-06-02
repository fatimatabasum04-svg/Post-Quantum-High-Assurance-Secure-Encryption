#ifndef TRIE_H
#define TRIE_H

#include <unordered_map>
#include <string>
#include <vector>

// Node structure for the Trie
struct TrieNode {
    std::unordered_map<char, TrieNode*> children;
    bool isEndOfWord;

    TrieNode() : isEndOfWord(false) {}
};

// Trie Class Definition
class Trie {
private:
    TrieNode* root;

    // Helper to recursively remove a word
    bool removeHelper(TrieNode* node, const std::string& word, int depth) {
        if (!node) return false;

        if (depth == word.size()) {
            if (node->isEndOfWord) {
                node->isEndOfWord = false;
                return node->children.empty(); // If true, delete this node
            }
            return false;
        }

        char ch = word[depth];
        if (node->children.find(ch) == node->children.end()) return false;

        bool shouldDeleteChild = removeHelper(node->children[ch], word, depth + 1);

        if (shouldDeleteChild) {
            delete node->children[ch];
            node->children.erase(ch);
            return !node->isEndOfWord && node->children.empty();
        }

        return false;
    }

    // Helper to collect all words from a given node (DFS)
    void collectWords(TrieNode* node, std::string currentPrefix, std::vector<std::string>& results) {
        if (node->isEndOfWord) {
            results.push_back(currentPrefix);
        }
        for (auto const& pair : node->children) {
            collectWords(pair.second, currentPrefix + pair.first, results);
        }
    }

public:
    Trie() { root = new TrieNode(); }

    void insert(const std::string& word) {
        TrieNode* current = root;
        for (char ch : word) {
            if (current->children.find(ch) == current->children.end()) {
                current->children[ch] = new TrieNode();
            }
            current = current->children[ch];
        }
        current->isEndOfWord = true;
    }

    void remove(const std::string& word) {
        removeHelper(root, word, 0);
    }

    // Returns a list of all users starting with the given prefix
    std::vector<std::string> autocomplete(const std::string& prefix) {
        TrieNode* current = root;
        std::vector<std::string> results;
        for (char ch : prefix) {
            if (current->children.find(ch) == current->children.end()) {
                return results; // Return empty if prefix not found
            }
            current = current->children[ch];
        }
        collectWords(current, prefix, results);
        return results;
    }
};

#endif
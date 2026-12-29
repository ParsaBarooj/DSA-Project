#ifndef HASH_TABLE_HPP
#define HASH_TABLE_HPP

#include "Node.hpp"

// Node lookup by cafe number.
// Owns inserted Node objects; callers use non-owning Node*.
class HashTable {
public:
    HashTable();
    ~HashTable();

    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    void insert(Node* node);
    Node* find(int number) const;

private:
    struct Bucket {
        int index;
        DynamicList<Node*> nodes;
        Bucket* next;

        Bucket(int index, Bucket* next) : index(index), next(next) {}
    };

    static constexpr int kBucketCount = 127;
    Bucket* buckets_ = nullptr;

    int hash(int number) const;
    Bucket* findBucket(int index) const;
};

#endif
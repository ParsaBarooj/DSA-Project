#include "HashTable.hpp"

#include <memory>

HashTable::HashTable() = default;

HashTable::~HashTable() {
    while (buckets_ != nullptr) {
        Bucket* bucket = buckets_;
        buckets_ = bucket->next;

        for (auto* item = bucket->nodes.head(); item != nullptr; item = item->next) {
            delete item->value;
        }

        delete bucket;
    }
}

void HashTable::insert(Node* node) {
    if (node == nullptr) {
        return;
    }

    Node* existing = find(node->number);
    if (existing == node) {
        return;
    }

    std::unique_ptr<Node> incoming(node);
    if (existing != nullptr) {
        return;
    }

    const int index = hash(node->number);
    Bucket* bucket = findBucket(index);
    if (bucket == nullptr) {
        auto newBucket = std::make_unique<Bucket>(index, buckets_);
        newBucket->nodes.pushBack(node);
        buckets_ = newBucket.release();
    } else {
        bucket->nodes.pushBack(node);
    }

    incoming.release();
}

Node* HashTable::find(int number) const {
    const Bucket* bucket = findBucket(hash(number));
    if (bucket == nullptr) {
        return nullptr;
    }

    for (auto* item = bucket->nodes.head(); item != nullptr; item = item->next) {
        if (item->value->number == number) {
            return item->value;
        }
    }

    return nullptr;
}

int HashTable::hash(int number) const {
    const int index = number % kBucketCount;
    return index < 0 ? index + kBucketCount : index;
}

HashTable::Bucket* HashTable::findBucket(int index) const {
    for (Bucket* bucket = buckets_; bucket != nullptr; bucket = bucket->next) {
        if (bucket->index == index) {
            return bucket;
        }
    }

    return nullptr;
}
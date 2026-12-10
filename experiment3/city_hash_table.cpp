#include "city_hash_table.h"

int CityHashTable::nextPrime(int value) {
    if (value <= 2) {
        return 2;
    }
    int candidate = value | 1;
    while (true) {
        bool isPrime = true;
        for (int divisor = 3; divisor <= candidate / divisor; divisor += 2) {
            if (candidate % divisor == 0) {
                isPrime = false;
                break;
            }
        }
        if (isPrime) {
            return candidate;
        }
        candidate += 2;
    }
}

CityHashTable::CityHashTable(int initialCapacity) {
    capacity = nextPrime(initialCapacity < 2 ? 2 : initialCapacity);
    size = 0;
    buckets = new BucketNode*[capacity];
    for (int index = 0; index < capacity; ++index) {
        buckets[index] = nullptr;
    }
}

CityHashTable::~CityHashTable() {
    clear();
    delete[] buckets;
    buckets = nullptr;
}

unsigned int CityHashTable::hashName(const std::string& cityName) const {
    unsigned int hashValue = 0;
    for (std::string::size_type index = 0; index < cityName.size(); ++index) {
        hashValue = hashValue * 131 + static_cast<unsigned char>(cityName[index]);
    }
    return hashValue;
}

int CityHashTable::find(const std::string& cityName) const {
    int bucketIndex = static_cast<int>(
        hashName(cityName) % static_cast<unsigned int>(capacity));
    BucketNode* node = buckets[bucketIndex];
    while (node != nullptr) {
        if (node->cityName == cityName) {
            return node->cityId;
        }
        node = node->next;
    }
    return -1;
}

void CityHashTable::rehash(int newCapacity) {
    BucketNode** newBuckets = new BucketNode*[newCapacity];
    for (int index = 0; index < newCapacity; ++index) {
        newBuckets[index] = nullptr;
    }
    for (int index = 0; index < capacity; ++index) {
        BucketNode* node = buckets[index];
        while (node != nullptr) {
            BucketNode* nextNode = node->next;
            int targetIndex = static_cast<int>(
                hashName(node->cityName) % static_cast<unsigned int>(newCapacity));
            node->next = newBuckets[targetIndex];
            newBuckets[targetIndex] = node;
            node = nextNode;
        }
    }
    delete[] buckets;
    buckets = newBuckets;
    capacity = newCapacity;
}

bool CityHashTable::insert(const std::string& cityName, int cityId) {
    if (cityId < 0) {
        return false;
    }
    if (find(cityName) >= 0) {
        return false;
    }
    if ((size + 1) * 4 > capacity * 3) {
        rehash(nextPrime(capacity * 2 + 1));
    }
    int bucketIndex = static_cast<int>(
        hashName(cityName) % static_cast<unsigned int>(capacity));
    BucketNode* node = new BucketNode;
    node->cityName = cityName;
    node->cityId = cityId;
    node->next = buckets[bucketIndex];
    buckets[bucketIndex] = node;
    ++size;
    return true;
}

bool CityHashTable::remove(const std::string& cityName) {
    int bucketIndex = static_cast<int>(
        hashName(cityName) % static_cast<unsigned int>(capacity));
    BucketNode* previous = nullptr;
    BucketNode* node = buckets[bucketIndex];
    while (node != nullptr) {
        if (node->cityName == cityName) {
            if (previous == nullptr) {
                buckets[bucketIndex] = node->next;
            } else {
                previous->next = node->next;
            }
            delete node;
            --size;
            return true;
        }
        previous = node;
        node = node->next;
    }
    return false;
}

void CityHashTable::clear() {
    for (int index = 0; index < capacity; ++index) {
        BucketNode* node = buckets[index];
        while (node != nullptr) {
            BucketNode* nextNode = node->next;
            delete node;
            node = nextNode;
        }
        buckets[index] = nullptr;
    }
    size = 0;
}

int CityHashTable::getSize() const {
    return size;
}

int CityHashTable::getCapacity() const {
    return capacity;
}

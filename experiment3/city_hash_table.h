#ifndef EXPERIMENT3_CITY_HASH_TABLE_H
#define EXPERIMENT3_CITY_HASH_TABLE_H

#include <string>

class CityHashTable {
public:
    explicit CityHashTable(int initialCapacity = 17);
    ~CityHashTable();
    CityHashTable(const CityHashTable&) = delete;
    CityHashTable& operator=(const CityHashTable&) = delete;

    int find(const std::string& cityName) const;
    bool insert(const std::string& cityName, int cityId);
    bool remove(const std::string& cityName);
    void clear();

    int getSize() const;
    int getCapacity() const;

private:
    struct BucketNode {
        std::string cityName;
        int cityId;
        BucketNode* next;
    };

    BucketNode** buckets;
    int capacity;
    int size;

    unsigned int hashName(const std::string& cityName) const;
    void rehash(int newCapacity);
    static int nextPrime(int value);
};

#endif

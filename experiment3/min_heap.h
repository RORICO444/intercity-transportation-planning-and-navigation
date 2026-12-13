#ifndef EXPERIMENT3_MIN_HEAP_H
#define EXPERIMENT3_MIN_HEAP_H

class MinHeap {
public:
    explicit MinHeap(int requestedCapacity);
    ~MinHeap();

    bool heapPush(int cityId, int distance);
    bool heapPop(int& cityId, int& distance);
    bool heapTop(int& cityId, int& distance) const;
    bool heapEmpty() const;

private:
    struct HeapEntry {
        int cityId;
        int distance;
    };

    MinHeap(const MinHeap&) = delete;
    MinHeap& operator=(const MinHeap&) = delete;

    bool hasHigherPriority(int leftIndex, int rightIndex) const;
    void swapEntries(int leftIndex, int rightIndex);
    void siftUp(int index);
    void siftDown(int index);

    int capacity;
    int size;
    HeapEntry* entries;
};

#endif

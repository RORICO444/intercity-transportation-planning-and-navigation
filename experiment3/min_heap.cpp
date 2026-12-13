#include "min_heap.h"

MinHeap::MinHeap(int requestedCapacity)
    : capacity(requestedCapacity > 0 ? requestedCapacity : 0),
      size(0),
      entries(nullptr) {
    if (capacity > 0) {
        entries = new HeapEntry[capacity];
    }
}

MinHeap::~MinHeap() {
    delete[] entries;
}

bool MinHeap::heapPush(int cityId, int distance) {
    if (entries == nullptr || size >= capacity || cityId < 0 || distance < 0) {
        return false;
    }
    entries[size].cityId = cityId;
    entries[size].distance = distance;
    ++size;
    siftUp(size - 1);
    return true;
}

bool MinHeap::heapPop(int& cityId, int& distance) {
    if (heapEmpty()) {
        return false;
    }
    cityId = entries[0].cityId;
    distance = entries[0].distance;
    --size;
    if (size > 0) {
        entries[0] = entries[size];
        siftDown(0);
    }
    return true;
}

bool MinHeap::heapTop(int& cityId, int& distance) const {
    if (heapEmpty()) {
        return false;
    }
    cityId = entries[0].cityId;
    distance = entries[0].distance;
    return true;
}

bool MinHeap::heapEmpty() const {
    return size == 0;
}

bool MinHeap::hasHigherPriority(int leftIndex, int rightIndex) const {
    if (entries[leftIndex].distance != entries[rightIndex].distance) {
        return entries[leftIndex].distance < entries[rightIndex].distance;
    }
    return entries[leftIndex].cityId < entries[rightIndex].cityId;
}

void MinHeap::swapEntries(int leftIndex, int rightIndex) {
    HeapEntry saved = entries[leftIndex];
    entries[leftIndex] = entries[rightIndex];
    entries[rightIndex] = saved;
}

void MinHeap::siftUp(int index) {
    while (index > 0) {
        int parent = (index - 1) / 2;
        if (!hasHigherPriority(index, parent)) {
            break;
        }
        swapEntries(index, parent);
        index = parent;
    }
}

void MinHeap::siftDown(int index) {
    while (true) {
        int left = index * 2 + 1;
        int right = left + 1;
        int best = index;
        if (left < size && hasHigherPriority(left, best)) {
            best = left;
        }
        if (right < size && hasHigherPriority(right, best)) {
            best = right;
        }
        if (best == index) {
            break;
        }
        swapEntries(index, best);
        index = best;
    }
}

#ifndef QUEUE_H

#define QUEUE_H

#include "config.h"
#include <deque>
#include <stdexcept>

template<typename T>
class FIFOQueue {
public:
    FIFOQueue(size_t maxSize) : maxSize(maxSize) {}

    // Add an element to the queue
    void enqueue(const T& item) {
        if (queue.size() >= maxSize) {
          DEBUG_PRINTLN("queue overflow");
          // throw std::overflow_error("Queue is full");
          return;
        }
        queue.push_back(item);
    }

    // Remove and return the front element of the queue
    T dequeue() {
        if (queue.empty()) {
            DEBUG_PRINTLN("queue underflow");
            // throw std::underflow_error("Queue is empty");
        }
        T item = queue.front();
        queue.pop_front();
        return item;
    }

    // Check if the queue is empty
    bool isEmpty() const {
        return queue.empty();
    }

    // Check if the queue is full
    bool isFull() const {
        return queue.size() >= maxSize;
    }

    // Get the size of the queue
    size_t size() const {
        return queue.size();
    }

    // Get the maximum size of the queue
    size_t getMaxSize() const {
        return maxSize;
    }

    // Access the i-th element
    T& at(size_t i) {
        if (i >= queue.size()) {
            // throw std::out_of_range("Index out of range");
            DEBUG_PRINTLN("Index out of range");
        }
        return queue.at(i); // Use std::deque's at() method
    }

    const T& at(size_t i) const {
        if (i >= queue.size()) {
            // throw std::out_of_range("Index out of range");
            DEBUG_PRINTLN("Index out of range");
        }
        return queue.at(i); // Use std::deque's at() method
    }

    // Clear the queue
    void clear() {
        queue.clear();
    }
private:
    std::deque<T> queue;
    size_t maxSize;
};


#endif
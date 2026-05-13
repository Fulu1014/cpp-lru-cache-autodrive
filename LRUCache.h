#ifndef LRU_CACHE_H
#define LRU_CACHE_H

#include <iostream>
#include <unordered_map>
#include <string>
#include <mutex>
#include <utility>

struct Node {
    std::string frame_id;
    std::string sensor_data;
    Node* prev;
    Node* next;

    Node(std::string k, std::string v)
        : frame_id(std::move(k)), sensor_data(std::move(v)), prev(nullptr), next(nullptr) {}
};

class LRUCache {
private:
    int capacity_;
    std::unordered_map<std::string, Node*> cache_;
    Node* head_;
    Node* tail_;
    mutable std::mutex mtx_;

    // 内部辅助函数（私有，不加锁）
    void addToHead(Node* node) {
        node->prev = head_;
        node->next = head_->next;
        head_->next->prev = node;
        head_->next = node;
    }

    void removeNode(Node* node) {
        node->prev->next = node->next;
        node->next->prev = node->prev;
    }

    void moveToHead(Node* node) {
        removeNode(node);
        addToHead(node);
    }

    Node* removeTail() {
        Node* res = tail_->prev;
        removeNode(res);
        return res;
    }

    // 释放所有节点内存
    void freeAllNodes() {
        Node* curr = head_;
        while (curr != nullptr) {
            Node* next = curr->next;
            delete curr;
            curr = next;
        }
    }

public:
    // 构造函数
    explicit LRUCache(int cap) : capacity_(cap) {
        if (cap <= 0) {
            throw std::invalid_argument("Cache capacity must be a positive integer");
        }
        
        head_ = new Node("HEAD", "");
        tail_ = new Node("TAIL", "");
        head_->next = tail_;
        tail_->prev = head_;
    }

    // 析构函数
    ~LRUCache() {
        std::lock_guard<std::mutex> lock(mtx_);
        freeAllNodes();
    }

    // 禁用拷贝构造和拷贝赋值（避免浅拷贝问题，工业界标准做法）
    LRUCache(const LRUCache&) = delete;
    LRUCache& operator=(const LRUCache&) = delete;

    // 移动构造函数
    LRUCache(LRUCache&& other) noexcept {
        std::lock_guard<std::mutex> lock(other.mtx_);
        
        capacity_ = other.capacity_;
        cache_ = std::move(other.cache_);
        head_ = other.head_;
        tail_ = other.tail_;

        // 将原对象置为空状态
        other.capacity_ = 0;
        other.head_ = nullptr;
        other.tail_ = nullptr;
    }

    // 移动赋值运算符
    LRUCache& operator=(LRUCache&& other) noexcept {
        if (this == &other) {
            return *this;
        }

        std::lock(mtx_, other.mtx_);
        std::lock_guard<std::mutex> lock1(mtx_, std::adopt_lock);
        std::lock_guard<std::mutex> lock2(other.mtx_, std::adopt_lock);

        // 释放当前对象资源
        freeAllNodes();

        // 转移资源所有权
        capacity_ = other.capacity_;
        cache_ = std::move(other.cache_);
        head_ = other.head_;
        tail_ = other.tail_;

        // 将原对象置为空状态
        other.capacity_ = 0;
        other.head_ = nullptr;
        other.tail_ = nullptr;

        return *this;
    }

    // 线程安全的获取数据
    std::string get(const std::string& frame_id) {
        std::lock_guard<std::mutex> lock(mtx_);

        auto it = cache_.find(frame_id);
        if (it == cache_.end()) {
            return "NOT_FOUND";
        }

        Node* node = it->second;
        moveToHead(node);
        return node->sensor_data;
    }

    // 线程安全的存入数据
    void put(std::string frame_id, std::string sensor_data) {
        std::lock_guard<std::mutex> lock(mtx_);

        auto it = cache_.find(frame_id);
        if (it != cache_.end()) {
            // 节点已存在，更新数据并移到头部
            Node* node = it->second;
            node->sensor_data = std::move(sensor_data);
            moveToHead(node);
        } else {
            // 节点不存在，创建新节点
            Node* newNode = new Node(std::move(frame_id), std::move(sensor_data));
            cache_[newNode->frame_id] = newNode;
            addToHead(newNode);

            // 超过容量，淘汰最久未使用的节点
            if (cache_.size() > capacity_) {
                Node* tailNode = removeTail();
                cache_.erase(tailNode->frame_id);
                delete tailNode;
            }
        }
    }

    // 清空缓存
    void clear() {
        std::lock_guard<std::mutex> lock(mtx_);
        
        cache_.clear();
        
        // 释放HEAD和TAIL之间的所有节点
        Node* curr = head_->next;
        while (curr != tail_) {
            Node* next = curr->next;
            delete curr;
            curr = next;
        }
        
        // 重新链接HEAD和TAIL
        head_->next = tail_;
        tail_->prev = head_;
    }

    // 获取当前缓存大小
    size_t size() const {
        std::lock_guard<std::mutex> lock(mtx_);
        return cache_.size();
    }

    // 判断缓存是否为空
    bool empty() const {
        std::lock_guard<std::mutex> lock(mtx_);
        return cache_.empty();
    }

    // 获取缓存容量
    int capacity() const {
        std::lock_guard<std::mutex> lock(mtx_);
        return capacity_;
    }

    // 检查是否存在指定键
    bool contains(const std::string& frame_id) const {
        std::lock_guard<std::mutex> lock(mtx_);
        return cache_.count(frame_id) > 0;
    }
};

#endif // LRU_CACHE_H
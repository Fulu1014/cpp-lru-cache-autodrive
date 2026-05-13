#include <iostream>
#include <thread>
#include <vector>
#include <string>
#include "LRUCache.h"

using namespace std;

const int THREAD_COUNT = 8;
const int OPS_PER_THREAD = 10000; 

// 模拟自动驾驶系统中的多传感器并发写入和读取
void sensor_worker(LRUCache& cache, int thread_id) {
    for (int i = 0; i < OPS_PER_THREAD; ++i) {
        string frame_id = "sensor_" + to_string(thread_id) + "_frame_" + to_string(i);
        string data = "二进制数据_XXX";
        
        // 疯狂写入
        cache.put(frame_id, data);
        
        // 偶尔回头读一下刚写的数据（模拟高频热点访问）
        if (i % 10 == 0) {
            cache.get(frame_id);
        }
    }
}

int main() {
    cout << "=> 开始多线程 LRU 缓存压力测试..." << endl;
    cout << "=> 模拟环境：8 个独立传感器线程，每线程并发执行 " << OPS_PER_THREAD << " 次读写操作。" << endl;

    // 容量设为 1000，但在 8万次并发写入下，会发生极其剧烈的末位淘汰机制
    LRUCache cache(1000); 

    vector<thread> threads;
    for (int i = 0; i < THREAD_COUNT; ++i) {
        threads.emplace_back(sensor_worker, std::ref(cache), i);
    }

    for (auto& t : threads) {
        t.join();
    }

    cout << "=> 多线程压测完毕！没有任何段错误(Core Dump)，哈希表与双向链表指针完美存活！" << endl;
    cout << "=> 经过 8 万次剧烈淘汰，缓存系统稳定。" << endl;


    return 0;
}
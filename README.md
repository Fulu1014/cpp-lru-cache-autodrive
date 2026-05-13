# 线程安全 LRU 缓存（工业级 C++ 实现）

基于 C++11 实现的**生产级 LRU（Least Recently Used）缓存**，采用双向链表 + 哈希表架构，全线程安全设计，O (1) 时间复杂度读写操作。专为高并发服务器场景优化，可直接集成到遥测数据网关项目，用于缓存热点传感器数据，大幅减少数据库查询压力。

## 🚀 项目亮点

工业级线程安全

极致性能

```
get
```

```
put
```

```
delete
```

内存安全

现代 C++ 设计

完整 API 体系

异常安全

头文件仅用

## 🛠️ 技术栈

- **编程语言**：C++11（兼容 C++14/17/20）
- **核心数据结构**：双向链表 + `std::unordered_map` 哈希表
- **线程同步**：`std::mutex` + `std::lock_guard` RAII 锁
- **设计模式**：RAII 资源管理、移动语义、禁用拷贝语义

## ✨ 核心功能

### 1. LRU 淘汰策略

- 自动维护缓存访问顺序，每次访问的缓存项移到链表头部
- 缓存容量满时，自动淘汰链表尾部**最久未使用**的缓存项
- 支持动态容量配置（构造时指定，运行时不可修改）

### 2. 全线程安全

- 所有公共方法（`get`/`put`/`clear`/`size` 等）均加锁保护
- 析构函数加锁，避免多线程下销毁对象时的竞态条件
- 移动操作加锁，保证资源转移过程中的线程安全

### 3. 内存安全保证

- 禁用拷贝构造和拷贝赋值运算符，避免浅拷贝导致的双重释放
- 析构函数自动遍历链表释放所有节点内存
- `clear()` 方法清空缓存并释放所有节点内存，可重复使用缓存对象

### 4. 现代 C++ 优化

- 所有字符串参数使用右值引用 + `std::move`，避免深拷贝
- 支持移动构造和移动赋值，高效转移缓存所有权
- `mutable` 修饰互斥锁，保证 `const` 方法也能正常加锁

## 📖 快速使用示例

### 1. 基本使用

cpp

运行

```
#include "LRUCache.h"
#include <iostream>

int main() {
    // 创建容量为 100 的 LRU 缓存
    LRUCache cache(100);

    // 存入数据
    cache.put("sensor_001", "{\"temperature\":25.5,\"humidity\":60}");
    cache.put("sensor_002", "{\"temperature\":26.2,\"humidity\":58}");

    // 获取数据
    std::string data = cache.get("sensor_001");
    if (data != "NOT_FOUND") {
        std::cout << "传感器001数据: " << data << std::endl;
    }

    // 检查是否存在
    if (cache.contains("sensor_002")) {
        std::cout << "传感器002存在于缓存中" << std::endl;
    }

    // 获取缓存大小
    std::cout << "当前缓存大小: " << cache.size() << std::endl;

    // 清空缓存
    cache.clear();
    std::cout << "清空后缓存大小: " << cache.size() << std::endl;

    return 0;
}
```

### 2. 多线程使用示例

cpp

运行

```
#include "LRUCache.h"
#include <thread>
#include <vector>
#include <cassert>

LRUCache global_cache(1000);

void worker_thread(int thread_id) {
    for (int i = 0; i < 100; i++) {
        std::string key = "sensor_" + std::to_string(thread_id * 100 + i);
        std::string value = "data_" + std::to_string(i);
        
        global_cache.put(key, value);
        std::string res = global_cache.get(key);
        assert(res == value);
    }
}

int main() {
    std::vector<std::thread> threads;
    for (int i = 0; i < 10; i++) {
        threads.emplace_back(worker_thread, i);
    }

    for (auto& t : threads) {
        t.join();
    }

    std::cout << "多线程测试完成，缓存大小: " << global_cache.size() << std::endl;
    return 0;
}
```

### 3. 集成到遥测数据网关

cpp

运行

```
// 在 http_conn.cpp 中添加
#include "LRUCache.h"

// 全局缓存，容量 1000，缓存最近的传感器数据
LRUCache sensor_cache(1000);

// 在遥测数据处理逻辑中
http_conn::HTTP_CODE http_conn::do_request() {
    if (m_method == GET && strncasecmp(m_url, "/api/sensor/", 11) == 0) {
        std::string device_id = m_url + 11;
        
        // 先查缓存
        std::string cached_data = sensor_cache.get(device_id);
        if (cached_data != "NOT_FOUND") {
            // 缓存命中，直接返回
            add_status_line(200, "OK");
            add_headers(cached_data.size());
            add_content(cached_data.c_str());
            return JSON_REQUEST;
        }
        
        // 缓存未命中，查数据库
        MYSQL* mysql = NULL;
        connectionRAII mysqlcon(&mysql, connection_pool::GetInstance());
        // ... 执行数据库查询 ...
        std::string db_data = query_result;
        
        // 存入缓存
        sensor_cache.put(device_id, db_data);
        
        // 返回数据
        add_status_line(200, "OK");
        add_headers(db_data.size());
        add_content(db_data.c_str());
        return JSON_REQUEST;
    }
}
```

## 📚 API 文档

### 构造函数

cpp

运行

```
explicit LRUCache(int capacity);
```

- **功能**：创建指定容量的 LRU 缓存
- **参数**：`capacity` - 缓存最大容量，必须为正整数
- **异常**：如果 `capacity <= 0`，抛出 `std::invalid_argument` 异常

### 析构函数

cpp

运行

```
~LRUCache();
```

- **功能**：自动释放所有缓存节点内存，线程安全

### 禁用拷贝语义

cpp

运行

```
LRUCache(const LRUCache&) = delete;
LRUCache& operator=(const LRUCache&) = delete;
```

- 禁止拷贝构造和拷贝赋值，避免浅拷贝导致的双重释放问题

### 移动语义

cpp

运行

```
LRUCache(LRUCache&& other) noexcept;
LRUCache& operator=(LRUCache&& other) noexcept;
```

- 支持移动构造和移动赋值，高效转移缓存所有权
- 移动后原对象变为空状态，不可再使用

### 核心操作

表格

| 方法                                                      | 功能             | 参数                                      | 返回值                                   |
| --------------------------------------------------------- | ---------------- | ----------------------------------------- | ---------------------------------------- |
| `std::string get(const std::string& frame_id)`            | 获取缓存数据     | `frame_id` - 缓存键                       | 存在返回对应值，不存在返回 `"NOT_FOUND"` |
| `void put(std::string frame_id, std::string sensor_data)` | 存入缓存数据     | `frame_id` - 缓存键`sensor_data` - 缓存值 | 无                                       |
| `void clear()`                                            | 清空所有缓存     | 无                                        | 无                                       |
| `size_t size() const`                                     | 获取当前缓存大小 | 无                                        | 当前缓存中的元素个数                     |
| `bool empty() const`                                      | 判断缓存是否为空 | 无                                        | 空返回 `true`，否则返回 `false`          |
| `int capacity() const`                                    | 获取缓存容量     | 无                                        | 缓存最大容量                             |
| `bool contains(const std::string& frame_id) const`        | 检查键是否存在   | `frame_id` - 缓存键                       | 存在返回 `true`，否则返回 `false`        |

## ⚡ 性能特点

- **时间复杂度**：所有操作均为 O (1) 平均时间复杂度
- **并发性能**：采用 `std::mutex` 轻量级互斥锁，低锁竞争场景下性能优异
- **内存开销**：每个缓存项额外占用两个指针（prev/next）和哈希表节点的内存
- **适用场景**：读多写少的热点数据缓存，QPS 可达 10 万 +（取决于硬件）

## 🎯 适用场景

1. **遥测数据网关**：缓存最近的传感器数据，减少数据库查询压力
2. **Web 服务器**：缓存热点静态文件、API 响应和用户会话
3. **数据库中间件**：缓存频繁查询的数据库记录，降低数据库负载
4. **微服务**：缓存服务配置和元数据，减少配置中心访问次数
5. **任何需要热点数据缓存的高并发 C++ 项目**

## 🚀 编译与运行

本项目是**头文件 - only 库**，无需编译，直接将 `LRUCache.h` 复制到你的项目中，包含头文件即可使用。

### 编译示例

bash

运行

```
# 编译示例程序
g++ -std=c++11 example.cpp -o lru_example -lpthread

# 运行
./lru_example
```

## 📁 项目目录结构

plaintext

```
lru-cache/
├── LRUCache.h    # 核心实现，单头文件
├── example.cpp   # 使用示例
└── README.md     # 项目文档
```

## 🔮 未来改进方向

-  支持缓存项过期时间（TTL）
-  替换为读写锁（`std::shared_mutex`），提高读多写少场景的并发性能
-  支持分片缓存，将缓存分成多个桶，每个桶独立加锁，大幅降低锁竞争
-  添加缓存命中率统计功能
-  支持批量操作（`batchGet`/`batchPut`）
-  支持缓存持久化到磁盘
-  添加内存使用量限制（按字节数限制，而非元素个数）

## 📧 联系方式

- 作者：黄福路
- 邮箱：709287419@qq.com
- GitHub：<https://github.com/fulu1014>/cpp-lru-cache-autodrive


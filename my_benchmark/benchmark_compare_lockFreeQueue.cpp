#include "../include/BS_thread_pool.hpp"        // BS线程池库头文件
#include "../include/LockFreeQueueThreadPool.h" // 你的线程池头文件
#include <atomic>                               // 原子操作支持
#include <chrono>                               // 时间库
#include <cmath>                                // 数学函数
#include <iostream>                             // 输入输出
#include <mutex>                                // 互斥锁
#include <vector>                               // 动态数组

/*
 * 编译命令：g++ -O3 -std=c++17 -I../include benchmark_compare_lockFreeQueue.cpp -o benchmark_compare_lockFreeQueue
 * 说明：使用最高优化级别O3，C++17标准，包含头文件目录
 */

// 复杂的计算任务函数
// 参数：task_id - 任务ID，complexity - 计算复杂度
// 返回值：计算结果
double complex_calculation(int task_id, int complexity)
{
    double result = 0.0;                 // 初始化结果变量
    for (int i = 0; i < complexity; ++i) // 根据复杂度循环
    {
        // 复杂的数学计算组合
        result += std::sin(task_id * 0.01 + i) * std::cos(task_id * 0.01 - i); // 正弦余弦组合
        result += std::sqrt(std::abs(std::tan(task_id + i)));                  // 平方根和正切组合
    }
    return result; // 返回最终计算结果
}

// 性能测试函数
// 参数：name - 测试名称，num_tasks - 任务数量，complexity - 任务复杂度
void run_test_with_atomic(const char* name, int num_tasks, int complexity)
{
    std::cout << "=== " << name << " ===\n";                                                 // 输出测试标题
    std::cout << "Number of tasks: " << num_tasks << ", Complexity: " << complexity << "\n"; // 输出测试参数

    std::atomic<int> completed_tasks{0}; // 原子计数器：已完成任务数
    double total_result = 0.0;           // 总计算结果
    std::mutex result_mutex;             // 互斥锁：保护总结果变量

    // 测试 BS::thread_pool
    {
        BS::thread_pool pool; // 创建BS线程池实例
        completed_tasks = 0;  // 重置已完成任务计数器
        total_result = 0.0;   // 重置总结果

        auto start = std::chrono::high_resolution_clock::now(); // 记录开始时间

        std::vector<std::future<void>> futures; // 存储future对象的向量
        for (int i = 0; i < num_tasks; ++i)     // 遍历所有任务
        {
            // 提交任务到线程池，使用lambda表达式捕获所需变量
            futures.push_back(pool.submit_task(
                [=, &completed_tasks, &total_result, &result_mutex] // 值捕获和引用捕获
                {
                    double result = complex_calculation(i, complexity); // 执行复杂计算
                    {
                        std::lock_guard<std::mutex> lock(result_mutex); // 加锁保护共享数据
                        total_result += result;                         // 累加计算结果
                    }
                    completed_tasks++; // 原子递增已完成任务数
                }));
        }

        // 等待所有任务完成
        for (auto& future : futures) // 遍历所有future
        {
            future.get(); // 阻塞等待任务完成
        }

        auto end = std::chrono::high_resolution_clock::now();                                  // 记录结束时间
        auto duration_us = std::chrono::duration_cast<std::chrono::microseconds>(end - start); // 计算耗时（微秒）
        double duration_ms = duration_us.count() / 1000.0;                                     // 转换为毫秒

        // 输出BS线程池的性能结果
        std::cout << "BS::thread_pool: " << duration_us.count() << " us (" << duration_ms << " ms) (Result: " << total_result << ")\n";
    }

    // 测试你的线程池
    {
        LockFreeQueueThreadPool pool(std::thread::hardware_concurrency()); // 创建你的线程池，线程数=CPU核心数
        completed_tasks = 0;                                               // 重置已完成任务计数器
        total_result = 0.0;                                                // 重置总结果

        auto start = std::chrono::high_resolution_clock::now(); // 记录开始时间

        std::vector<std::future<void>> futures; // 存储future对象的向量
        for (int i = 0; i < num_tasks; ++i)     // 遍历所有任务
        {
            // 提交任务到你的线程池
            futures.push_back(pool.submit(
                [=, &completed_tasks, &total_result, &result_mutex] // 值捕获和引用捕获
                {
                    double result = complex_calculation(i, complexity); // 执行复杂计算
                    {
                        std::lock_guard<std::mutex> lock(result_mutex); // 加锁保护共享数据
                        total_result += result;                         // 累加计算结果
                    }
                    completed_tasks++; // 原子递增已完成任务数
                }));
        }

        // 等待所有任务完成
        for (auto& future : futures) // 遍历所有future
        {
            future.get(); // 阻塞等待任务完成
        }

        auto end = std::chrono::high_resolution_clock::now();                                  // 记录结束时间
        auto duration_us = std::chrono::duration_cast<std::chrono::microseconds>(end - start); // 计算耗时（微秒）
        double duration_ms = duration_us.count() / 1000.0;                                     // 转换为毫秒

        // 输出你的线程池的性能结果
        std::cout << "My thread pool:    " << duration_us.count() << " us (" << duration_ms << " ms) (Result: " << total_result << ")\n";
    }
    std::cout << "\n"; // 输出空行分隔不同测试
}

// 主函数
int main()
{
    std::cout << "Starting thread pool performance comparison test...\n\n"; // 输出测试开始信息

    // 第一组测试：少量任务
    run_test_with_atomic("Light task test", 1000, 100);  // 轻量级测试：1000个简单任务
    run_test_with_atomic("Medium task test", 100, 1000); // 中等测试：100个中等复杂度任务
    run_test_with_atomic("Heavy task test", 10, 10000);  // 重量级测试：10个复杂任务

    std::cout << "Test completed!\n"; // 输出测试完成信息
    return 0;                         // 程序正常退出
}
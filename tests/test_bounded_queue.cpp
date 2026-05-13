#include <gtest/gtest.h>

#include <atomic>
#include <thread>
#include <vector>

#include "pipeline/bounded_queue.h"

using vcf::pipeline::BoundedQueue;

TEST(BoundedQueueTest, PushAndPop) {
    BoundedQueue<int> q(10);
    q.push(1);
    q.push(2);
    EXPECT_EQ(*q.pop(), 1);
    EXPECT_EQ(*q.pop(), 2);
}

TEST(BoundedQueueTest, ReturnsNulloptWhenClosedAndEmpty) {
    BoundedQueue<int> q(10);
    q.push(1);
    q.close();
    EXPECT_EQ(*q.pop(), 1);
    EXPECT_EQ(q.pop(), std::nullopt);
}

TEST(BoundedQueueTest, BlocksWhenFull) {
    BoundedQueue<int> q(2);
    q.push(1);
    q.push(2);

    std::atomic<bool> pushed{false};
    std::thread t([&] {
        q.push(3);
        pushed.store(true);
    });

    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    EXPECT_FALSE(pushed.load());

    q.pop();
    t.join();
    EXPECT_TRUE(pushed.load());
}

TEST(BoundedQueueTest, ConcurrentPushPop) {
    BoundedQueue<int> q(100);
    constexpr int N = 1000;
    std::atomic<int> sum{0};

    std::thread producer([&] {
        for (int i = 0; i < N; ++i) q.push(i);
        q.close();
    });

    std::thread consumer([&] {
        while (auto val = q.pop()) {
            sum.fetch_add(*val);
        }
    });

    producer.join();
    consumer.join();

    // Sum of 0..999 = 499500
    EXPECT_EQ(sum.load(), 499500);
}
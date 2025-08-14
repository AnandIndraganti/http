#pragma once

#include <condition_variable>
#include <functional>
#include <iostream>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>
using namespace std;

class ThreadPool {
 private:
  vector<thread> threads;
  queue<function<void()>> tasksQueue;
  mutex QueueLock;
  bool stop;
  condition_variable cv;

 public:
  ThreadPool(int cnt) : stop(false) {
    for (int i = 1; i <= cnt; i++) {
      threads.emplace_back([this]() {
        while (true) {
          function<void()> task;
          {
            unique_lock<mutex> lock(QueueLock);
            cv.wait(lock, [this]() { return stop || !tasksQueue.empty(); });
            if (stop && tasksQueue.empty()) return;
            task = move(tasksQueue.front());
            tasksQueue.pop();
          }
          task();
        }
      });
    }
  }
  ~ThreadPool() {
    {
      lock_guard<mutex> lock(QueueLock);
      stop = true;
    }
    cv.notify_all();
    for (auto& thread : threads) thread.join();
  }
  void enqueue(function<void()> task) {
    {
      lock_guard<mutex> lock(QueueLock);
      tasksQueue.push(task);
    }
    cv.notify_one();
  }
};
// int main() {
//   ThreadPool p(4);
//   for (int i = 0; i < 10; i++) {
//     p.enqueue([i]() {
//       {
//         static mutex printMutex;
//         lock_guard<mutex> guard(printMutex);
//         cout << "current task is " << i << " running in thread "
//              << this_thread::get_id() << endl;
//       }
//       this_thread::sleep_for(chrono::seconds(1));
//     });
//   }

//   this_thread::sleep_for(chrono::seconds(4));  // wait for all to finish
//   return 0;
// }

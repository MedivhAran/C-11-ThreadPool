#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <vector>
#include <functional>
#include <iostream>

class ThreadPool
{
public:
    ThreadPool(size_t numThreads):stop(false)
    {
        for (size_t i = 0; i < numThreads; ++i)
        {
            //创建线程，每个线程执行如下lambda表达式
            threads.emplace_back([this]{
                while(true)     //每个线程各自不断循环
                {
                    std::unique_lock<std::mutex> lock(mtx);
                    cv.wait(lock, [this]{return !tasks.empty() || stop;});  //等到任务队列不为空或者线程池停止

                    if (stop && tasks.empty())  return; //如果线程池停止且任务队列为空，退出线程

                    std::function<void()> task = std::move(tasks.front());   //.front()返回的是队列第一个元素的引用，是可修改的左值，std::move将其转换为右值引用
                    tasks.pop();
                    lock.unlock();
                    task();
                }          
                });
        }
    }

    ~ThreadPool()
    {
        {
            std::unique_lock<std::mutex> lock(mtx);
            stop = true;
        }
        cv.notify_all();   //通知所有线程
        for (auto& t: threads)
        {
            t.join();   //join到析构函数中，确保所有线程都结束
        }
    }


    template<typename F, typename... Args>
    void enqueue(F&& f, Args&&... args)    // &&表示右值引用，在函数模版里右值引用是万能引用，可以接受左值和右值
    {
        std::function<void()>task = std::bind(std::forward<F>(f), std::forward<Args>(args)...);
        std::unique_lock<std::mutex> lock(mtx);
        tasks.emplace(std::move(task));  //将任务加入任务队列
        cv.notify_one();   //通知一个线程
    }




private:
    std::vector<std::thread> threads;   //创建一个线程数组
    std::queue<std::function<void()>> tasks;    //任务队列,每个任务是一个函数
    std::mutex mtx;
    std::condition_variable cv;  //条件变量

    bool stop;  //是否停止线程池
};

int main()
{
    ThreadPool pool(4);
    pool.enqueue([]{
        //任务1
        for (int i = 0; i < 5; ++i)
        {
            std::cout << "Task 1 - " << i << std::endl;
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    });
    pool.enqueue([]{
        //任务2
        for (int i = 0; i < 5; ++i)
        {
            std::cout << "Task 2 - " << i << std::endl;
            std::this_thread::sleep_for(std::chrono::milliseconds(150));
        }
    });
}
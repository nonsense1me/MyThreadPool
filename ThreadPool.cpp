#include "ThreadPool.h"
#include <iostream>

ThreadPool::ThreadPool(size_t threads) :stop(false) 
{
	for (size_t i = 0; i < threads;++i) 
	{
		workers.emplace_back(
			[this] {
				while (true) 
				{
					function<void()> task;
					// 定义一个函数对象，用于存储从任务队列中取出的任务

					{
						unique_lock<mutex> lock(this -> queue_mutex);// 创建一个 unique_lock 对象，锁定任务队列的互斥锁，以确保线程安全地访问任务队列
						this->condition.wait(lock, 
							[this] {return this->stop || !this->tasks.empty(); });//这行与"ThreadPool.h"的第71行相呼应
						// 等待条件变量，直到线程池停止或任务队列不为空。条件变量会在有新任务加入或线程池停止时被通知，以唤醒等待的线程
						//为什么传入一个lock? 因为 condition_variable 的 wait 函数需要一个 unique_lock 对象来管理互斥锁的锁定和解锁。当调用 wait 时，线程会自动释放互斥锁并进入等待状态，直到条件满足时再次获得互斥锁并继续执行。因此，传入一个 unique_lock 对象是为了确保在等待期间线程能够正确地管理互斥锁的状态。
						//该行代码生效后，线程会进入等待状态，直到有新任务加入或线程池停止。当条件满足时，线程会被唤醒并继续执行后续的代码。
						if (this -> stop && this -> tasks.empty()) {
							return; // 如果线程池已停止且任务队列为空，退出线程
						}

						task = move(this->tasks.front()); 
						// 从任务队列中取出一个任务，并使用 move 语义将其移动到 task 变量中
						//move 是 C++11 引入的一个函数模板，用于实现移动语义。通过使用 move，我们可以将一个对象的资源（如内存、文件句柄等）从一个对象转移到另一个对象，而不是进行复制。这对于提高性能非常有用，特别是当对象包含大量数据或资源时。通过使用 move，我们可以避免不必要的复制操作，从而提高程序的效率。
						//为什么要使用 move 语义？因为任务队列中的任务可能是一个复杂的对象，包含大量的数据或资源。通过使用 move 语义，我们可以将任务的资源直接转移到 task 变量中，而不需要进行复制操作，这样可以提高性能并减少内存开销。

						this->tasks.pop(); // 从任务队列中移除已经取出的任务
					
					}

					task(); // 执行任务
					
				}
			}
		);
	}
}

ThreadPool::~ThreadPool() 
{
	{
		unique_lock<mutex> lock(queue_mutex); // 加锁保护任务队列
		stop = true; // 设置停止标志，通知所有线程停止工作
	}


	condition.notify_all(); // 通知所有线程有新任务或线程池停止
	//notify_all()：这是 condition_variable 类的一个成员函数，用于通知所有等待在该条件变量上的线程。当调用 notify_all() 时，所有正在等待该条件变量的线程都会被唤醒，并继续执行。通过使用 notify_all()，我们可以通知所有工作线程有新任务需要处理或线程池已经停止，从而确保所有线程能够正确地响应这些事件。
	//所有线程被唤醒后，它们会检查线程池的状态，如果线程池已经停止且任务队列为空，它们将退出循环并结束线程的执行。
	for (thread &worker : workers) {
		worker.join(); // 等待所有线程完成
	}

}
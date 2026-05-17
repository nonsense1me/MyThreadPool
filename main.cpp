#include "ThreadPool.h"
#include <iostream>// 仅用于测试输出
#include <chrono> // 仅用于测试输出

int main() {

	ThreadPool pool(4); // 创建一个包含 4 个工作线程的线程池

	for (int i = 0; i < 10;++i)
	{
		pool.enqueue([i] {
			cout << "Task " << i << " is running in thread " 
				<< this_thread::get_id() 
				<< endl;

			// 模拟一些工作
			this_thread::sleep_for(chrono::milliseconds(100));

			});
	}

	this_thread::sleep_for(chrono::seconds(2)); // 等待所有任务完成

	cout << "All tasks completed." << endl;

	return 0;
	// 线程池析构，自动等待所有线程结束
}
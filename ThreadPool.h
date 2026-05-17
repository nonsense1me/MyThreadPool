#ifndef THREADPOOL_H

#define THREADPOOL_H
#include<future>
#include<thread>
#include<vector>
#include<queue>
#include<functional>
#include<memory>
#include<type_traits>
using namespace std;
class ThreadPool {
public:
	// 构造函数：启动 threads 个工作线程
	explicit ThreadPool(size_t threads);
	// 析构函数：等待所有线程完成，然后销毁
	~ThreadPool();

	// 提交任务：接受任何可调用对象（函数、lambda）
	template<class F,class... Args>
	auto enqueue(F&& f, Args&&... args) 
		-> future<typename result_of<F(Args...)>::type>;
	//&&：完美转发，保持参数的值类别（左值或右值），&表示传递引用，&&表示传递右值引用,F&& f：接受一个可调用对象，Args&&... args：接受任意数量的参数
	//可调用对象:函数指针、函数对象（重载了 operator() 的类的实例）和 lambda 表达式等都可以被视为可调用对象。
	//result_of<F(Args...)>::type：这是一个类型萃取工具，用于推断调用 F(Args...) 的返回类型。它会根据传入的函数和参数类型，计算出函数调用的结果类型。
	//typename：这是一个 C++ 关键字，用于在模板中指示后面的表达式是一个类型，而不是一个值。
	//::type：这是一个常见的命名约定，用于表示类型萃取工具中推断出的类型。
	//typename与::type的组合：在模板中，使用 typename 来告诉编译器后面的表达式是一个类型，而不是一个值。result_of<F(Args...)>::type 是一个类型萃取工具，用于推断调用 F(Args...) 的返回类型。通过 typename result_of<F(Args...)>::type，我们可以获取到函数调用的结果类型，并将其作为 future 的模板参数，以便在 enqueue 函数中返回一个 future 对象，该对象将持有函数调用的结果。

	size_t getWorkerCount() const {
		return workers.size();
	} // 获取工作线程数量

private:
	vector<thread> workers; // 工作线程池
	queue<function<void()>> tasks;// 任务队列 function<void()>：表示一个不接受参数且没有返回值的可调用对象，可以存储任何符合该签名的函数、lambda 表达式或函数对象。
	//function<> 是 C++ 标准库中的一个模板类，用于封装可调用对象，使其具有统一的接口。通过使用 function<void()>，我们可以将不同类型的可调用对象存储在同一个队列中，并在需要时调用它们。
	mutex queue_mutex; // 保护任务队列的互斥锁
	condition_variable condition; // 用于通知工作线程有新任务
	bool stop; // 标志线程池是否停止

};
template<class F,class... Args>
auto ThreadPool::enqueue(F&& f,Args&&... args)
	-> future<typename result_of<F(Args...)>::type>
{
	using return_type = typename result_of<F(Args...)>::type;// 定义 return_type：这是一个类型别名，用于表示函数调用的返回类型。通过使用 typename result_of<F(Args...)>::type，我们可以推断出调用 F(Args...) 的返回类型，并将其作为 return_type 的定义。


	// 封装任务：packaged_task 可以获取返回值
	auto task = make_shared<packaged_task<return_type()>>(
		bind(forward<F>(f), forward<Args>(args)...)
	);
		//make_shared  是 C++11 引入的一个函数模板，用于创建一个对象并返回一个指向该对象的智能指针（shared_ptr）。它提供了一种更安全、更高效的方式来创建和管理动态分配的对象。
		//packaged_task 是 C++11 引入的一个类模板，用于封装一个可调用对象（函数、lambda 表达式等），并提供一个 future 对象来获取该可调用对象的结果。通过使用 packaged_task，我们可以将一个任务封装成一个对象，并在需要时执行它，同时能够获取到任务的返回值。
		//return_type()：这是一个类型别名，用于表示函数调用的返回类型。通过使用 typename result_of<F(Args...)>::type，我们可以推断出调用 F(Args...) 的返回类型，并将其作为 return_type 的定义。
		//bind：这是一个函数模板，用于将一个可调用对象与其参数绑定在一起，生成一个新的可调用对象。通过使用 bind，我们可以创建一个新的函数对象，该对象在调用时会自动传递指定的参数。
		//forward<F>(f)：这是一个函数模板，用于实现完美转发。它将参数 f 转发为其原始类型（左值或右值）。通过使用 forward<F>(f)，我们可以保持参数的值类别，确保在调用 bind 时正确地传递参数。

	future<return_type> res = task->get_future();
	// 获取 future 对象，用于获取任务结果
	//task->get_future()：这是一个成员函数调用，用于获取与 packaged_task 关联的 future 对象。通过调用 get_future()，我们可以获得一个 future 对象，该对象将持有任务执行的结果。当任务完成时，我们可以通过 future 对象来获取结果。

	
	{
		unique_lock<mutex> lock(queue_mutex); // 加锁保护任务队列
		if (stop) {
			throw runtime_error("enqueue on stopped ThreadPool");
		}
		tasks.emplace([task]() { (*task)(); }); // 将任务添加到队列中
	}


	condition.notify_one(); // 通知一个工作线程有新任务,notify_one()：这是 condition_variable 类的一个成员函数，用于通知一个等待在该条件变量上的线程。当调用 notify_one() 时，如果有一个或多个线程正在等待该条件变量，它将随机选择其中一个线程并唤醒它，使其继续执行。通过使用 notify_one()，我们可以通知工作线程有新任务需要处理，从而提高线程池的效率。
	return res; // 返回 future 对象
}		




#endif // !THREADPOOL_H

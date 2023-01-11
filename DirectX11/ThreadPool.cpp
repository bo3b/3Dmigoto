#include "ThreadPool.h"

#include "globals.h"

static boost::asio::thread_pool* regex_async_pool = nullptr;
static boost::asio::thread_pool* regex_compile_pool = nullptr;
static boost::asio::thread_pool* save_config_pool = nullptr;

size_t get_num_threads()
{
	if (G->shader_regex_thread_pool_num > 0)
		return G->shader_regex_thread_pool_num;
	else {
		SYSTEM_INFO sysinfo;
		GetSystemInfo(&sysinfo);
		return ((int)sysinfo.dwNumberOfProcessors - 8) > 4 ? sysinfo.dwNumberOfProcessors - 8 : 4;
	}
}
boost::asio::thread_pool* get_pool()
{
	if (G->shader_regex_thread_pool_num == -1)
		return new boost::asio::thread_pool();
	else
		return new boost::asio::thread_pool(get_num_threads());
}
boost::asio::thread_pool* get_regex_async_pool()
{
	if (!regex_async_pool)
		regex_async_pool = get_pool();
	return regex_async_pool;
}
boost::asio::thread_pool* get_regex_compile_pool()
{
	if (!regex_compile_pool)
		regex_compile_pool = get_pool();
	return regex_compile_pool;
}

void delete_regex_compile_pool()
{
	if (regex_compile_pool)
	{
		regex_compile_pool->join();
		delete regex_compile_pool;
		regex_compile_pool = nullptr;
	}
}

bool have_regex_async_pool()
{
	return regex_async_pool;
}

bool have_regex_compile_pool()
{
	return regex_compile_pool;
}

void create_save_config_pool()
{
	save_config_pool = new boost::asio::thread_pool(1);;
}


boost::asio::thread_pool* get_save_config_pool()
{
	return save_config_pool;
}

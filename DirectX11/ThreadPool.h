#pragma once

#include <boost/asio.hpp>

boost::asio::thread_pool* get_regex_async_pool();
boost::asio::thread_pool* get_regex_compile_pool();
void delete_regex_compile_pool();

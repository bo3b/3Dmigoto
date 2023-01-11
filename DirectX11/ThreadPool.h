#pragma once

#include <boost/asio.hpp>

boost::asio::thread_pool* get_regex_async_pool();
boost::asio::thread_pool* get_regex_compile_pool();
boost::asio::thread_pool* get_save_config_pool();
void delete_regex_compile_pool();

bool have_regex_async_pool();
bool have_regex_compile_pool();
void create_save_config_pool();
#include "stdafx.h"
#include <iostream>
#include <thread>
#include <vector>
#include <string>
#include <mutex>
#include <atomic>
#include <chrono>

using namespace std;
using namespace std::chrono_literals;


atomic<int> client_counter(0);


enum MemoryOrder {
	RELAXED,
	ACQUIRE_RELEASE,
	SEQUENTIAL_CONSISTENT
};


void increment_client(MemoryOrder order) {
	switch (order) {
	case RELAXED:
		client_counter.fetch_add(1, memory_order_relaxed);
		break;
	case ACQUIRE_RELEASE:
		client_counter.fetch_add(1, memory_order_acq_rel);
		break;
	case SEQUENTIAL_CONSISTENT:
		client_counter++;  
		break;
	}
}


void decrement_client(MemoryOrder order) {
	switch (order) {
	case RELAXED:
		client_counter.fetch_sub(1, memory_order_relaxed);
		break;
	case ACQUIRE_RELEASE:
		client_counter.fetch_sub(1, memory_order_acq_rel);
		break;
	case SEQUENTIAL_CONSISTENT:
		client_counter--; 
		break;
	}
}


int get_client_count(MemoryOrder order) {
	switch (order) {
	case RELAXED:
		return client_counter.load(memory_order_relaxed);
	case ACQUIRE_RELEASE:
		return client_counter.load(memory_order_acquire);
	case SEQUENTIAL_CONSISTENT:
		return client_counter.load();
	}
	return 0;
}


void client_connection(int id, MemoryOrder order) {
	cout << "Клиент " << id << " подключается\n";
	increment_client(order);

	this_thread::sleep_for(500ms);

	cout << "Клиент " << id << " отключается\n";
	decrement_client(order);
}


void non_atomic_demo() {
	static int non_atomic_counter = 0;
	non_atomic_counter++;
}


int main() {
	setlocale(LC_ALL, "Russian");
	cout << "Начальное количество клиентов: "
		<< get_client_count(SEQUENTIAL_CONSISTENT) << "\n\n";

	vector<thread> clients;
	for (int i = 1; i <= 10; ++i) {
		MemoryOrder order = (i % 3 == 0) ? SEQUENTIAL_CONSISTENT :
			(i % 2 == 0) ? ACQUIRE_RELEASE : RELAXED;

		clients.emplace_back(client_connection, i, order);
	}
	for (auto& t : clients) {
		t.join();
	}
	cout << "\nФинальное количество клиентов: "
		<< get_client_count(SEQUENTIAL_CONSISTENT) << "\n";
	cout << "\nПроверка разных моделей упорядочения:\n";
	cout << "Relaxed: " << get_client_count(RELAXED) << "\n";
	cout << "Acquire: " << get_client_count(ACQUIRE_RELEASE) << "\n";
	cout << "Sequential: " << get_client_count(SEQUENTIAL_CONSISTENT) << "\n";

	return 0;
}


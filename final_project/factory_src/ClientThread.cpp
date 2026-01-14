#include "ClientThread.h"
#include "Messages.h"

#include <iostream>

ClientThreadClass::ClientThreadClass() {}

void ClientThreadClass::ThreadBody(std::string ip, int port, int id, int orders, int type) {
	customer_id = id;
	num_orders = orders;
	robot_type = type;
	if (!stub.Init(ip, port)) {
		std::cout << "Thread " << customer_id << " failed to connect" << std::endl;
		return;
	}
	
	// Type 1: Robot orders
	// Type 2: Read requests
	// Type 3: Scan and print all customer records (client-only)
	if (type == 1) {
		// First, read the current last order number for this customer
		int starting_order = 0;
		CustomerRequest read_request;
		CustomerRecord existing_record;
		read_request.SetRequest(customer_id, -1, 2);  // Read current record
		existing_record = stub.ReadRecord(read_request);
		
		// If customer exists, start from last_order + 1, otherwise start from 0
		if (existing_record.GetCustomerId() != -1) {
			starting_order = existing_record.GetLastOrder() + 1;
		}
		
		// Place robot orders starting from the appropriate order number
		for (int i = 0; i < num_orders; i++) {
			CustomerRequest request;
			RobotInfo robot;
			request.SetRequest(customer_id, starting_order + i, 1);  // Cumulative order numbers

			timer.Start();
			robot = stub.Order(request);
			timer.EndAndMerge();

			if (!robot.IsValid()) {
				std::cout << "Invalid robot " << customer_id << std::endl;
				break;	
			}
		}
	} else if (type == 2) {
		// Read customer records
		for (int i = 0; i < num_orders; i++) {
			CustomerRequest request;
			CustomerRecord record;
			request.SetRequest(customer_id, -1, 2);  // request_type = 2 (read request), order_number = -1

			timer.Start();
			record = stub.ReadRecord(request);
			timer.EndAndMerge();

			if (!record.IsValid()) {
				std::cout << "Invalid record for customer " << customer_id << std::endl;
				break;
			}
		}
	} else if (type == 3) {
		// Scan all customer records from 0 to num_orders and print them
		for (int i = 0; i < num_orders; i++) {
			CustomerRequest request;
			CustomerRecord record;
			request.SetRequest(i, -1, 2);  // Scan customer_id from 0 to num_orders

			timer.Start();
			record = stub.ReadRecord(request);
			timer.EndAndMerge();

			// Only print if record exists (customer_id != -1)
			if (record.GetCustomerId() != -1) {
				std::cout << record.GetCustomerId() << "\t" << record.GetLastOrder() << std::endl;
			}
		}
	}
}

ClientTimer ClientThreadClass::GetTimer() {
	return timer;	
}


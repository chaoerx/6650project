#include <chrono>
#include <iostream>
#include <mutex>
#include <thread>
#include <vector>

#include "ServerSocket.h"
#include "ServerThread.h"

int main(int argc, char *argv[]) {
	int port;
	int factory_id;
	int num_peers;
	int engineer_cnt = 0;
	ServerSocket socket;
	std::unique_ptr<ServerSocket> new_socket;
	std::vector<std::thread> thread_vector;
	
	// Parse command line: ./server [port] [unique ID] [# peers] (repeat [ID] [IP] [port])
	if (argc < 4) {
		std::cout << "not enough arguments" << std::endl;
		std::cout << argv[0] << " [port #] [unique ID] [# peers] ([peer ID] [peer IP] [peer port])..." << std::endl;
		return 0;
	}
	
	port = atoi(argv[1]);
	factory_id = atoi(argv[2]);
	num_peers = atoi(argv[3]);
	
	// Check if we have enough arguments for all peers
	if (argc < 4 + num_peers * 3) {
		std::cout << "not enough peer arguments" << std::endl;
		std::cout << "Expected " << num_peers << " peers, each with [ID] [IP] [port]" << std::endl;
		return 0;
	}
	
	// Create factory with this factory's ID
	RobotFactory *factory = new RobotFactory(factory_id);
	
	// Parse peer information
	int arg_idx = 4;
	for (int i = 0; i < num_peers; i++) {
		int peer_id = atoi(argv[arg_idx++]);
		std::string peer_ip = argv[arg_idx++];
		int peer_port = atoi(argv[arg_idx++]);
		
		factory->AddPeer(peer_id, peer_ip, peer_port);
		std::cout << "Added peer: ID=" << peer_id << " IP=" << peer_ip << " Port=" << peer_port << std::endl;
	}

	if (!socket.Init(port)) {
		std::cout << "Socket initialization failed" << std::endl;
		return 0;
	}
	
	std::cout << "Factory " << factory_id << " listening on port " << port << std::endl;

	// Create single admin thread (PFA)
	std::thread admin_thread(&RobotFactory::AdminThread, factory, engineer_cnt++);
	thread_vector.push_back(std::move(admin_thread));
	std::cout << "Factory " << factory_id << " admin thread started" << std::endl;

	// Give other servers a moment to come online, then connect to peers
	std::cout << "Factory " << factory_id << " connecting to peers..." << std::endl;
	std::this_thread::sleep_for(std::chrono::seconds(2)); // Allow time for peers to start
	factory->ConnectToPeers();

	// Start peer monitor thread after initial connections are attempted
	std::thread monitor_thread(&RobotFactory::PeerMonitorThread, factory);
	thread_vector.push_back(std::move(monitor_thread));
	//std::cout << "Factory " << factory_id << " peer monitor thread started" << std::endl;

	// Accept connections (both customers and PFAs from other factories)
	while ((new_socket = socket.Accept())) {
		std::thread engineer_thread(&RobotFactory::EngineerThread, factory, 
				std::move(new_socket), engineer_cnt++);
		thread_vector.push_back(std::move(engineer_thread));
	}
	
	return 0;
}

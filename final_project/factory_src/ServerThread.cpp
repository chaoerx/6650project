#include <iostream>
#include <memory>

#include "ServerThread.h"
#include "ServerStub.h"
#include "DocOpCodes.h"
#include "OTTransform.h"

RobotFactory::RobotFactory(int id) {
	factory_id = id;
	primary_id = -1;
	last_index = -1;
	committed_index = -1;
	doc_last_index = -1;
	doc_committed_index = -1;
	doc_sync_ready = false;
}

void RobotFactory::AddPeer(int peer_id, std::string peer_ip, int peer_port) {
	if (peer_id == factory_id) {
		//std::cout << "Skipping self peer entry (ID=" << peer_id << ")" << std::endl;
		return;
	}
	
	for (const auto& existing : peers) {
		if (existing.id == peer_id) {
			//std::cout << "Peer ID " << peer_id << " already added. Skipping duplicate entry." << std::endl;
			return;
		}
	}
	
	PeerInfo peer;
	peer.id = peer_id;
	peer.ip = peer_ip;
	peer.port = peer_port;
	peer.connected = false;
	peers.push_back(peer);
}

void RobotFactory::ConnectToPeers() {
	//std::cout << "Factory " << factory_id << " attempting to connect to " << peers.size() << " peers..." << std::endl;
	
	// Retry connection attempts for peers that fail initially
	const int MAX_RETRIES = 5;
	for (int retry = 0; retry < MAX_RETRIES; retry++) {
		bool all_connected = true;
		
		for (auto& peer : peers) {
			if (!peer.connected && !peer.failed) {
				all_connected = false;
				//std::cout << "  Connecting to peer " << peer.id << " at " << peer.ip << ":" << peer.port;
				//if (retry > 0) std::cout << " (retry " << retry << ")" << std::endl;
				
				
				if (peer.socket.Init(peer.ip, peer.port)) {
					// Send identification message as PFA
					IdentityMsg id_msg;
					id_msg.SetIdentity(1);  // 1 = PFA
					char buffer[32];
					id_msg.Marshal(buffer);
					if (peer.socket.Send(buffer, id_msg.Size(), 0)) {
						peer.connected = true;
						peer.failed = false;
						//std::cout << "  ✓ Factory " << factory_id << " connected to peer " << peer.id << std::endl;
						
						// Catch up peer with document operations
						doc_lock.lock();
						int doc_committed = doc_committed_index;
						doc_lock.unlock();
						if (doc_committed >= 0) {
							//std::cout << "  Catching up newly connected peer " << peer.id << " with " << (doc_committed + 1) << " document operations" << std::endl;
							CatchUpPeerDocuments(peer);
						}
					} else {
						//std::cout << "  ✗ Failed to send identity to peer " << peer.id << std::endl;
						peer.socket.Close();
					}
				} else {
					//std::cout << "  ✗ Failed to connect to peer " << peer.id << " at " << peer.ip << ":" << peer.port << std::endl;
				}
			}
		}
		
		if (all_connected) {
			//std::cout << "All peers connected successfully!" << std::endl;
			break;
		}
		
		// Wait 1 second before retry (except on last attempt)
		if (retry < MAX_RETRIES - 1) {
			std::this_thread::sleep_for(std::chrono::seconds(1));
		}
	}

}

bool RobotFactory::TryReconnectPeer(PeerInfo& peer) {
	if (peer.socket.Init(peer.ip, peer.port)) {
		// Send identification message as PFA
		IdentityMsg id_msg;
		id_msg.SetIdentity(1);
		char buffer[32];
		id_msg.Marshal(buffer);
		if (peer.socket.Send(buffer, id_msg.Size(), 0)) {
			peer.connected = true;
			peer.failed = false;
			//std::cout << "  ✓ Peer " << peer.id << " reconnected!" << std::endl;
			return true;
		}
	}
	return false;
}

void RobotFactory::CatchUpPeer(PeerInfo& peer) {
	//std::cout << "  Catching up peer " << peer.id << " with " << (committed_index + 1) << " log entries..." << std::endl;
	
	// Send all committed log entries one by one
	for (int i = 0; i <= committed_index; i++) {
		ReplicationRequest req;
		// During catch-up: commit each entry as we send it
		// committed_index in request = i (commit this entry)
		// last_index in request = i (this entry)
		req.SetRequest(factory_id, i, i, smr_log[i]);
		
		char buffer[64];
		req.Marshal(buffer);
		if (!peer.socket.Send(buffer, req.Size(), 0)) {
			//std::cout << "  ✗ Failed to send catch-up entry " << i << " to peer " << peer.id << std::endl;
			peer.socket.Close();
			peer.connected = false;
			peer.failed = true;
			return;
		}
		
		ReplicationResponse resp;
		if (!peer.socket.Recv(buffer, resp.Size(), 0)) {
			//std::cout << "  ✗ Failed to receive catch-up response " << i << " from peer " << peer.id << std::endl;
			peer.socket.Close();
			peer.connected = false;
			peer.failed = true;
			return;
		}
	}
	
	//std::cout << "  ✓ Peer " << peer.id << " caught up successfully" << std::endl;
}

void RobotFactory::MarkDocSyncReady() {
	int local_last = -1;
	{
		std::lock_guard<std::mutex> doc_guard(doc_lock);
		local_last = doc_last_index;
	}
	
	bool should_rebuild = false;
	{
		std::lock_guard<std::mutex> record_guard(record_lock);
		if (!doc_sync_ready && doc_committed_index >= 0 && local_last >= doc_committed_index) {
			doc_sync_ready = true;
			should_rebuild = true;
		}
	}
	
	if (should_rebuild) {
		std::vector<DocOp> log_copy;
		{
			std::lock_guard<std::mutex> doc_guard(doc_lock);
			log_copy = doc_smr_log;
		}
		doc_state.RebuildFromLog(log_copy);
		//std::cout << "[Sync] Factory " << factory_id << " rebuilt document from log (" 
		          //<< log_copy.size() << " ops)" << std::endl;
	}
}

void RobotFactory::CatchUpPeerDocuments(PeerInfo& peer) {
	doc_lock.lock();
	int doc_committed = doc_committed_index;
	doc_lock.unlock();
	
	//std::cout << "  Catching up peer " << peer.id << " with " << (doc_committed + 1) 
	          //<< " document operations..." << std::endl;
	
	// Send all committed document operations one by one
	for (int i = 0; i <= doc_committed; i++) {
		doc_lock.lock();
		record_lock.lock();
		DocumentReplicationRequest req;
		req.SetRequest(primary_id, i, i, doc_smr_log[i]);
		record_lock.unlock();
		doc_lock.unlock();
		
		char buffer[128];
		req.Marshal(buffer);
		if (!peer.socket.Send(buffer, req.Size(), 0)) {
			//std::cout << "  ✗ Failed to send doc catch-up entry " << i << " to peer " << peer.id << std::endl;
			peer.socket.Close();
			peer.connected = false;
			peer.failed = true;
			return;
		}
		
		ReplicationResponse resp;
		if (!peer.socket.Recv(buffer, resp.Size(), 0)) {
			//std::cout << "  ✗ Failed to receive doc catch-up response " << i << " from peer " << peer.id << std::endl;
			peer.socket.Close();
			peer.connected = false;
			peer.failed = true;
			return;
		}
	}
	
	//std::cout << "  ✓ Peer " << peer.id << " caught up with documents successfully" << std::endl;
	
}

int RobotFactory::CountLivePeers() {
	int count = 0;
	for (auto& peer : peers) {
		if (peer.id == factory_id) {
			continue; 
		}
		if (peer.connected && !peer.failed) {
			count++;
		}
	}
	return count;
}

void RobotFactory::ReplicateToPeers(MapOp op) {
	// Send replication request to all peers sequentially
	std::cout << "Replicating to peers: op={" << op.opcode << "," << op.arg1 << "," << op.arg2 << "}" << std::endl;
	
	for (auto& peer : peers) {
		// Try to reconnect failed peers (recovery)
		if (peer.id == factory_id) {
			continue;
		}
		
		if (peer.failed && !peer.connected) {
			std::cout << "  Attempting to reconnect to failed peer " << peer.id << "..." << std::endl;
			if (TryReconnectPeer(peer)) {
				// Peer recovered! Catch it up with all log entries
				CatchUpPeer(peer);
			}
		}
		
		if (peer.id == factory_id) {
			continue;
		}
		
		if (peer.connected && !peer.failed) {
			// Create replication request
			ReplicationRequest req;
			req.SetRequest(factory_id, committed_index, last_index, op);
			
			// Send request
			char buffer[64];
			req.Marshal(buffer);
			if (!peer.socket.Send(buffer, req.Size(), 0)) {
				std::cout << "  ✗ Peer " << peer.id << " failed (send error)" << std::endl;
				peer.socket.Close();  // Explicitly close the failed socket
				peer.connected = false;
				peer.failed = true;
				continue;
			}
			
			// Receive response
			ReplicationResponse resp;
			if (!peer.socket.Recv(buffer, resp.Size(), 0)) {
				std::cout << "  ✗ Peer " << peer.id << " failed (recv error)" << std::endl;
				peer.socket.Close();  // Explicitly close the failed socket
				peer.connected = false;
				peer.failed = true;
				continue;
			}
			resp.Unmarshal(buffer);
			
			if (!resp.GetSuccess()) {
				std::cout << "  ✗ Replication to peer " << peer.id << " failed" << std::endl;
			} else {
				std::cout << "  ✓ Replicated to peer " << peer.id << std::endl;
			}
		} else if (peer.failed) {
			std::cout << "  ⊘ Peer " << peer.id << " is failed, skipping" << std::endl;
		}
	}
	
	std::cout << "Replication complete to " << CountLivePeers() << " live peers" << std::endl;
}

RobotInfo RobotFactory::CreateRegularRobot(CustomerRequest request, int engineer_id) {
	RobotInfo robot;
	robot.CopyRequest(request);
	robot.SetEngineerId(engineer_id);

	// Create a promise/future to wait for admin to complete
	std::promise<int> prom;
	std::future<int> fut = prom.get_future();

	// Create admin request
	std::unique_ptr<AdminRequest> req = std::unique_ptr<AdminRequest>(new AdminRequest);
	req->robot = robot;
	req->prom = std::move(prom);

	// Add to admin request queue
	arq_lock.lock();
	arq.push(std::move(req));
	arq_cv.notify_one();
	arq_lock.unlock();

	// Wait for admin to complete and get admin_id
	int admin_id = fut.get();
	robot.SetAdminId(admin_id);
	
	return robot;
}

CustomerRecord RobotFactory::ReadCustomerRecord(CustomerRequest request, int engineer_id) {
	CustomerRecord record;
	int customer_id = request.GetCustomerId();

	// Read from customer_record map with proper locking
	record_lock.lock();
	auto it = customer_record.find(customer_id);
	if (it != customer_record.end()) {
		// Customer found in map
		record.SetRecord(customer_id, it->second);
	} else {
		// Customer not found - return -1 values
		record.SetRecord(-1, -1);
	}
	record_lock.unlock();

	return record;
}

DocumentContent RobotFactory::ProcessDocumentRequest(DocumentRequest request, int engineer_id) {
	DocumentContent content;
	int client_id = request.GetClientId();
	int op_type = request.GetOperationType();
	int position = request.GetPosition();
	char character = request.GetCharacter();
	
	/*std::cout << "Processing document request: client=" << client_id 
	          << " op=" << op_type << " pos=" << position 
	          << " char='" << character << "'" << std::endl;*/
	
	if (op_type == DOC_OP_READ) {
		bool defer_to_primary = (!doc_sync_ready && primary_id != -1 && primary_id != factory_id);
		if (defer_to_primary) {
			DocumentContent pending;
			pending.SetServerId(factory_id);
			pending.SetPrimaryHint(primary_id);
			return pending;  // invalid → client will try the hinted primary
		}
		// Simple read - ensure our local state matches the replicated log
		bool has_log_entries = false;
		std::vector<DocOp> log_copy;
		
		doc_lock.lock();
		if (!doc_smr_log.empty()) {
			has_log_entries = true;
			log_copy = doc_smr_log;
		}
		doc_lock.unlock();
		
		if (doc_state.GetDocumentLength() == 0 && has_log_entries) {
			//std::cout << "[Doc] Local document empty but log has " << log_copy.size()
			          //<< " entries. Rebuilding from log..." << std::endl;
			doc_state.RebuildFromLog(log_copy);
		}
		
		std::string doc = doc_state.GetDocumentCopy();
		content.SetContent(doc);
		content.SetServerId(factory_id);
		content.SetPrimaryHint(primary_id);
		//std::cout << "Read request: returning document of length " << doc.length() << std::endl;
		return content;
	}
	
	// For insert/delete operations, create DocOp and replicate
	DocOp op = doc_state.CreateDocOp(op_type, position, character, client_id);
	op.origin_server_id = factory_id;
	
	// Only the current primary is allowed to accept write operations
	bool can_accept = false;
	bool needs_election = false;
	bool sync_ready_snapshot = false;
	bool empty_log_snapshot = false;
	record_lock.lock();
	if (primary_id == -1) {
		needs_election = true;
		sync_ready_snapshot = doc_sync_ready;
	} else if (primary_id == factory_id) {
		can_accept = true;
	}
	record_lock.unlock();
	if (needs_election) {
		std::lock_guard<std::mutex> doc_guard(doc_lock);
		empty_log_snapshot = (doc_last_index < 0);
	}
	
	if (needs_election) {
		if (sync_ready_snapshot || empty_log_snapshot || CountLivePeers() == 0) {
			//std::cout << "Factory " << factory_id << " becoming primary (first write)" << std::endl;
			record_lock.lock();
			primary_id = factory_id;
			record_lock.unlock();
			can_accept = true;
		}
	}
	
	if (!can_accept) {
		// Reject write so client can fail over to the real primary
		DocumentContent err;
		err.SetServerId(factory_id);
		err.SetPrimaryHint(primary_id);
		return err;
	}

	
	// Apply operation locally
	doc_lock.lock();
	
	// Track this operation to prevent duplicate application
	applied_ops.insert(std::make_pair(op.origin_server_id, op.seq_num));
	
	bool success = doc_state.ApplyOperation(op);
	if (success) {
		// Append to document log
		doc_last_index++;
		if (doc_last_index >= (int)doc_smr_log.size()) {
			doc_smr_log.resize(doc_last_index + 1);
		}
		doc_smr_log[doc_last_index] = op;
	}
	std::string doc = doc_state.GetDocumentCopy();
	doc_lock.unlock();
	
	if (success) {
		// Mark this server as having authoritative document state
		MarkDocSyncReady();

		// Mark this operation committed locally before replication so peers
		// receive the up-to-date committed index
		doc_lock.lock();
		doc_committed_index = doc_last_index;
		doc_lock.unlock();
		
		// Replicate to peers
		ReplicateDocOpToPeers(op);
	}
	
	// Return current document state
	content.SetContent(doc);
	content.SetServerId(factory_id);
	content.SetPrimaryHint(primary_id);
	return content;
}

void RobotFactory::ReplicateDocOpToPeers(DocOp op) {
	//std::cout << "Replicating document operation to peers: op=" << op.opcode 
	          //<< " pos=" << op.position << " char='" << op.character << "'" << std::endl;
	
	for (auto& peer : peers) {
		// Try to reconnect failed peers (recovery)
		if (peer.id == factory_id) {
			continue;
		}
		if (peer.failed && !peer.connected) {
			//std::cout << "  Attempting to reconnect to failed peer " << peer.id << "..." << std::endl;
			if (TryReconnectPeer(peer)) {
				// Peer recovered! Catch it up with documents
				CatchUpPeerDocuments(peer);
			}
		}
		
		if (peer.id == factory_id) {
			continue;
		}
		if (peer.connected && !peer.failed) {
			// Create document replication request
			doc_lock.lock();
			record_lock.lock();
			DocumentReplicationRequest req;
			req.SetRequest(primary_id, doc_committed_index, doc_last_index, op);
			record_lock.unlock();
			doc_lock.unlock();
			
			// Send request
			char buffer[128];
			req.Marshal(buffer);
			if (!peer.socket.Send(buffer, req.Size(), 0)) {
				//std::cout << "  ✗ Peer " << peer.id << " failed (doc send error)" << std::endl;
				peer.socket.Close();
				peer.connected = false;
				peer.failed = true;
				continue;
			}
			
			// Receive response
			ReplicationResponse resp;
			if (!peer.socket.Recv(buffer, resp.Size(), 0)) {
				//std::cout << "  ✗ Peer " << peer.id << " failed (doc recv error)" << std::endl;
				peer.socket.Close();
				peer.connected = false;
				peer.failed = true;
				continue;
			}
			resp.Unmarshal(buffer);
			
			if (!resp.GetSuccess()) {
				//std::cout << "  ✗ Document replication to peer " << peer.id << " failed" << std::endl;
			} else {
				//std::cout << "  ✓ Document replicated to peer " << peer.id << std::endl;
			}
		} else if (peer.failed) {
			//std::cout << "  ⊘ Peer " << peer.id << " is failed, skipping doc replication" << std::endl;
		}
	}
	
	//std::cout << "Document replication complete to " << CountLivePeers() << " live peers" << std::endl;
}

void RobotFactory::SendHeartbeatToPeer(PeerInfo& peer) {
	DocOp heartbeat;
	heartbeat.opcode = DOC_OP_HEARTBEAT;
	heartbeat.position = -1;
	heartbeat.character = '\0';
	heartbeat.client_id = -1;
	heartbeat.seq_num = -1;
	
	doc_lock.lock();
	int local_committed = doc_committed_index;
	int local_last = doc_last_index;
	doc_lock.unlock();
	
	record_lock.lock();
	int current_primary = primary_id;
	record_lock.unlock();
	
	DocumentReplicationRequest req;
	req.SetRequest(current_primary, local_committed, local_last, heartbeat);
	
	char buffer[128];
	req.Marshal(buffer);
	if (!peer.socket.Send(buffer, req.Size(), 0)) {
		//std::cout << "[Heartbeat] ✗ Peer " << peer.id << " failed (send error)" << std::endl;
		peer.socket.Close();
		peer.connected = false;
		peer.failed = true;
		return;
	}
	
	ReplicationResponse resp;
	if (!peer.socket.Recv(buffer, resp.Size(), 0)) {
		//std::cout << "[Heartbeat] ✗ Peer " << peer.id << " failed (recv error)" << std::endl;
		peer.socket.Close();
		peer.connected = false;
		peer.failed = true;
		return;
	}
}

void RobotFactory::EngineerThread(std::unique_ptr<ServerSocket> socket, int id) {
	int engineer_id = id;
	ServerStub stub;
	stub.Init(std::move(socket));

	// First, receive identification message
	IdentityMsg id_msg = stub.ReceiveIdentity();
	int id_type = id_msg.GetIdentityType();
	
	if (id_type == 0) {
		// Customer/Document Editor connection - Engineer role
		// Handle DocumentRequests for collaborative document editing
		//std::cout << "Engineer thread " << engineer_id << " handling document editor connection" << std::endl;
		
		// Send server list to client for failover support (peer servers)
		ServerListResponse server_list;
		for (const auto& peer : peers) {
			server_list.AddServer(peer.id, peer.ip, peer.port);
		}
		stub.SendServerList(server_list);
		//std::cout << "Sent " << server_list.GetNumServers() << " peer servers info to client" << std::endl;
		
		while (true) {
			DocumentRequest doc_request = stub.ReceiveDocumentRequest();
			if (!doc_request.IsValid()) {
				//std::cout << "Connection closed or invalid document request" << std::endl;
				break;
			}
			
			// Process document operation
			DocumentContent content = ProcessDocumentRequest(doc_request, engineer_id);
			stub.SendDocumentContent(content);
		}
	} else if (id_type == 1) {
		// PFA connection - IFA (Idle Factory Admin) role
		// Handle document replication only
		//std::cout << "Engineer thread " << engineer_id << " entering IFA role (document replication)" << std::endl;
		while (true) {
			// Receive document replication request
			DocumentReplicationRequest doc_rep_req = stub.ReceiveDocumentReplicationRequest();
			if (doc_rep_req.GetPrimaryId() == -1) {
				// Invalid message - connection closed or primary failed
				//std::cout << "Primary failure detected, terminating IFA thread" << std::endl;
				record_lock.lock();
				primary_id = -1;
				record_lock.unlock();
				break;
			}
			
			// Valid DocumentReplicationRequest - process document replication
			doc_lock.lock();
			
			// Set primary_id if not set
			record_lock.lock();
			if (primary_id == -1 || primary_id != doc_rep_req.GetPrimaryId()) {
				primary_id = doc_rep_req.GetPrimaryId();
			}
			record_lock.unlock();
			
			// Get the operation
			DocOp op = doc_rep_req.GetDocOp();
			
			if (op.opcode == DOC_OP_HEARTBEAT) {
				doc_lock.unlock();
				
				int sender_primary_id = doc_rep_req.GetPrimaryId();
				record_lock.lock();
				if (primary_id != sender_primary_id) {
					std::cout << "IFA heartbeat learning primary_id = " << sender_primary_id << std::endl;
					primary_id = sender_primary_id;
				}
				record_lock.unlock();
				
				ReplicationResponse resp;
				resp.SetSuccess(1);
				if (stub.SendReplicationResponse(resp) == 0) {
					std::cout << "Primary failure detected (heartbeat send error), terminating IFA thread" << std::endl;
					record_lock.lock();
					primary_id = -1;
					record_lock.unlock();
					break;
				}
				continue;
			}
			
			// Check if we've already applied this operation (duplicate detection)
			auto op_id = std::make_pair(op.origin_server_id, op.seq_num);
			if (applied_ops.find(op_id) != applied_ops.end()) {
				//std::cout << "IFA: Skipping duplicate operation (origin=" << op.origin_server_id
				          //<< ", seq=" << op.seq_num << ")" << std::endl;

				// Even if it's a duplicate, advance our log/indices so we stay in sync
				int req_last_index = doc_rep_req.GetLastIndex();
				if (req_last_index >= 0) {
					if (req_last_index >= (int)doc_smr_log.size()) {
						doc_smr_log.resize(req_last_index + 1);
					}
					doc_smr_log[req_last_index] = op;
					if (req_last_index > doc_last_index) {
						doc_last_index = req_last_index;
					}
				}
				
				int req_committed_index = doc_rep_req.GetCommittedIndex();
				if (req_committed_index > doc_committed_index) {
					doc_committed_index = req_committed_index;
				}
				
				doc_lock.unlock();
				MarkDocSyncReady();
				
				// Still send success response
				ReplicationResponse resp;
				resp.SetSuccess(1);
				stub.SendReplicationResponse(resp);
				continue;
			}
			
			// Transform operation against recently applied concurrent operations
			// (operations from this log index onwards that we applied locally)
			int req_last_index = doc_rep_req.GetLastIndex();
			DocOp transformed_op = op;
			
			for (int i = req_last_index; i <= doc_last_index; i++) {
				if (i < (int)doc_smr_log.size()) {
					DocOp& concurrent_op = doc_smr_log[i];
					// Transform if this is a different client's operation
					if (concurrent_op.client_id != op.client_id) {
						transformed_op = OT::Transform(transformed_op, concurrent_op);
					}
				}
			}
			
			// Write original op to doc_smr_log at last_index (for history)
			if (req_last_index >= (int)doc_smr_log.size()) {
				doc_smr_log.resize(req_last_index + 1);
			}
			doc_smr_log[req_last_index] = op;
			doc_last_index = req_last_index;
			
			// Mark operation as applied
			applied_ops.insert(op_id);
			
			// Apply TRANSFORMED operation to document state (skip if marked no-op)
			if (transformed_op.position >= 0) {
				doc_state.ApplyOperation(transformed_op);
				/*std::cout << "IFA applied transformed operation: original pos=" << op.position 
				          << " → transformed pos=" << transformed_op.position 
				          << ", op=" << op.opcode << ", char='" << op.character << "'" << std::endl;*/
			} else {
				//std::cout << "IFA skipped no-op operation (concurrent delete at same position)" << std::endl;
			}
			
			// Update committed index
			int req_committed_index = doc_rep_req.GetCommittedIndex();
			if (req_committed_index > doc_committed_index) {
				doc_committed_index = req_committed_index;
			}
			
			doc_lock.unlock();
			
			// Applying replicated operations means we're synchronized with the cluster
			MarkDocSyncReady();
			
			// Learn primary_id from the replication request when two recovered server both think they are primary
			int sender_primary_id = doc_rep_req.GetPrimaryId();
			record_lock.lock();
			if (primary_id != sender_primary_id) {
				//std::cout << "IFA learning primary_id = " << sender_primary_id 
						//<< " from replication message" << std::endl;
				primary_id = sender_primary_id;
			}
			record_lock.unlock();
			
			// Send response
			ReplicationResponse resp;
			resp.SetSuccess(1);
			if (stub.SendReplicationResponse(resp) == 0) {
				// Failed to send response - primary failed
				//std::cout << "Primary failure detected (send error), terminating IFA thread" << std::endl;
				record_lock.lock();
				primary_id = -1;
				record_lock.unlock();
				break;
			}
		}
	}
}

void RobotFactory::AdminThread(int id) {
	std::unique_lock<std::mutex> ul(arq_lock, std::defer_lock);
	
	while (true) {
		// Wait for admin requests
		ul.lock();
		if (arq.empty()) {
			arq_cv.wait(ul, [this]{ return !arq.empty(); });
		}

		auto req = std::move(arq.front());
		arq.pop();
		ul.unlock();

		// Get customer info from robot
		int customer_id = req->robot.GetCustomerId();
		int order_number = req->robot.GetOrderNumber();

		// Create map operation for the log
		MapOp op;
		op.opcode = 1;  // Update operation
		op.arg1 = customer_id;
		op.arg2 = order_number;

		record_lock.lock();
		
		// If we're not the current primary, become primary and connect to peers
		if (primary_id != factory_id) {
			std::cout << "Factory " << factory_id << " becoming primary (was primary_id=" << primary_id << ")" << std::endl;
			primary_id = factory_id;
			
			// Apply uncommitted entries when switching from idle to primary
			while (last_index > committed_index) {
				committed_index++;
				MapOp uncommitted_op = smr_log[committed_index];
				if (uncommitted_op.opcode == 1) {
					customer_record[uncommitted_op.arg1] = uncommitted_op.arg2;
				}
			}
			
			record_lock.unlock();
			ConnectToPeers();
			record_lock.lock();
		}
		
		// Append to log
		last_index++;
		if (last_index >= (int)smr_log.size()) {
			smr_log.resize(last_index + 1);
		}
		smr_log[last_index] = op;
		
		record_lock.unlock();
		
		// Replicate to all peers
		ReplicateToPeers(op);
		
		// After replication, apply to local map and commit
		record_lock.lock();
		committed_index = last_index;
		customer_record[customer_id] = order_number;
		record_lock.unlock();

		// Notify engineer that record update is complete
		req->prom.set_value(id);
	}
}

void RobotFactory::PeerMonitorThread() {
	//std::cout << "Factory " << factory_id << " peer monitor thread started" << std::endl;
	
	// Initial delay to let servers start up
	std::this_thread::sleep_for(std::chrono::seconds(1));
	
	// Aggressive initial connection attempts (every 1 second for first minute)
	int retry_count = 0;
	int retry_interval = 1;  // Start with 1 second
	
	while (true) {
		std::this_thread::sleep_for(std::chrono::seconds(retry_interval));
		
		// After 60 retries (1 minute), slow down to 5 second intervals
		if (retry_count > 60 && retry_interval == 1) {
			retry_interval = 5;
			//std::cout << "[Monitor] Switching to slower retry interval (5s)" << std::endl;
		}
		retry_count++;
		
		int current_primary;
		bool is_primary;
		bool sync_ready;
		{
			std::lock_guard<std::mutex> lock(record_lock);
			current_primary = primary_id;
			is_primary = (primary_id == factory_id);
			sync_ready = doc_sync_ready;
		}
		
		
		int failed_primary_id = -1; // prevent failover to failed primary
		bool became_primary = false;
		int live_peer_count = CountLivePeers();
		
		// For backup servers to check if current primary is dead and trigger re-election
		if (current_primary != -1 && current_primary != factory_id) {
			bool primary_alive = false;
			for (auto& peer : peers) {
				if (peer.id == current_primary) {
					primary_alive = (peer.connected && !peer.failed);
					break;
				}
			}
			
			if (!primary_alive) {
				//std::cout << "[Monitor] PRIMARY FAILURE DETECTED! Primary " << current_primary 
				          //<< " is dead. Resetting for re-election..." << std::endl;
				failed_primary_id = current_primary;
				std::lock_guard<std::mutex> lock(record_lock);
				if (primary_id == current_primary) {
					primary_id = -1;
					current_primary = -1;
					is_primary = false;
				}
			}
		}
		
		// Determine if we should become primary (lowest live ID wins)
		if (current_primary == -1) {
			if (!sync_ready && live_peer_count > 0) {
				//std::cout << "[Monitor] Factory " << factory_id
				          //<< " waiting for document catch-up before taking primary role" << std::endl;
				// Skip self-election until our document state is caught up
				continue;
			} else {
				bool has_lower_live_peer = false;
				//int lowest_live_peer_id = factory_id;
				for (auto& peer : peers) {
					if (peer.id == failed_primary_id) {
						continue;  // Skip recently failed primary
					}
					if (peer.connected && !peer.failed) {
						if (peer.id < factory_id) {
							has_lower_live_peer = true;
							//lowest_live_peer_id = peer.id;
							break;
						}
					}
				}
				
				if (!has_lower_live_peer) {
					std::lock_guard<std::mutex> lock(record_lock);
					if (primary_id != factory_id) {
						//std::cout << "[Monitor] Factory " << factory_id 
						//          << " elected as new primary (lowest live ID)" << std::endl;
					}
					primary_id = factory_id;
					is_primary = true;
					current_primary = factory_id;
					became_primary = true;
				} else {
					//std::cout << "[Monitor] Factory " << factory_id 
					//          << " deferring to lower-ID peer " << lowest_live_peer_id << std::endl;
					is_primary = false;
				}
			}
		}
		
		if (became_primary) {
			ConnectToPeers();
		}
		
		if (is_primary) {
			for (auto& peer : peers) {
				if (!peer.connected || peer.failed) {
					if (TryReconnectPeer(peer)) {
						doc_lock.lock();
						int docs_to_sync = doc_committed_index + 1;
						doc_lock.unlock();
						
						if (docs_to_sync > 0) {
							CatchUpPeerDocuments(peer);
						}
					}
				} else {
					SendHeartbeatToPeer(peer);
				}
			}
		}
		
		/*std::cout << "[Monitor] Factory " << factory_id
		          << " status: " << (is_primary ? "PRIMARY" : "BACKUP")
		          << ", live_peers=" << live_peer_count << std::endl;*/
	}
}

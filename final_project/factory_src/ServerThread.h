#ifndef __SERVERTHREAD_H__
#define __SERVERTHREAD_H__

#include <condition_variable>
#include <future>
#include <map>
#include <mutex>
#include <queue>
#include <set>
#include <string>
#include <thread>
#include <vector>

#include "ClientSocket.h"
#include "Messages.h"
#include "ServerSocket.h"
#include "DocumentState.h"

struct AdminRequest {
	RobotInfo robot;
	std::promise<int> prom;  // Returns admin_id when complete
};

struct PeerInfo {
	int id;
	std::string ip;
	int port;
	ClientSocket socket;
	bool connected;
	bool failed;  // True if peer has failed
	
	PeerInfo() : id(-1), port(-1), connected(false), failed(false) {}
};

class RobotFactory {
private:
	// Admin request queue
	std::queue<std::unique_ptr<AdminRequest>> arq;
	std::mutex arq_lock;
	std::condition_variable arq_cv;

	// Customer record map and state machine log
	std::map<int, int> customer_record;
	std::vector<MapOp> smr_log;
	std::mutex record_lock;  // Protects customer_record, smr_log, and indices

	// Document state for collaborative editing
	DocumentState doc_state;
	std::vector<DocOp> doc_smr_log;  // Document operation log for replication
	std::mutex doc_lock;  // Protects doc_state and doc_smr_log
	std::set<std::pair<int, int>> applied_ops;  // Track applied (origin_server_id, seq_num) to prevent duplicates
	
	// Document replication state
	int doc_last_index;       // Last index of doc_smr_log that has data
	int doc_committed_index;  // Last index where DocOp is committed and applied
	bool doc_sync_ready;      // True once this server has an up-to-date document

	// Replication state
	int last_index;       // Last index of smr_log that has data
	int committed_index;  // Last index where MapOp is committed and applied
	int primary_id;       // Production factory id (-1 if not set)
	int factory_id;       // This factory's ID
	
	// Peer factories
	std::vector<PeerInfo> peers;
	
	RobotInfo CreateRegularRobot(CustomerRequest request, int engineer_id);
	CustomerRecord ReadCustomerRecord(CustomerRequest request, int engineer_id);
	DocumentContent ProcessDocumentRequest(DocumentRequest request, int engineer_id);
	bool TryReconnectPeer(PeerInfo& peer);
	void CatchUpPeer(PeerInfo& peer);
	void CatchUpPeerDocuments(PeerInfo& peer);
	void ReplicateToPeers(MapOp op);
	void ReplicateDocOpToPeers(DocOp op);
	void SendHeartbeatToPeer(PeerInfo& peer);
	void MarkDocSyncReady();
	int CountLivePeers();
	
public:
	RobotFactory(int id);
	void AddPeer(int peer_id, std::string peer_ip, int peer_port);
	void ConnectToPeers();
	void EngineerThread(std::unique_ptr<ServerSocket> socket, int id);
	void AdminThread(int id);
	void PeerMonitorThread();  // Heartbeat/monitor thread for peer connections
};

#endif // end of #ifndef __SERVERTHREAD_H__

#ifndef __MESSAGES_H__
#define __MESSAGES_H__

#include <string>
#include <cstring>

// State machine log entry
struct MapOp {
	int opcode;   // operation code: 1 - update value
	int arg1;     // customer_id to apply the operation
	int arg2;     // parameter for the operation
};

// Document operation - for collaborative document editing
struct DocOp {
	int opcode;      // operation code: 1 - insert, 2 - delete, 3 - read
	int position;    // character position in document
	char character;  // character to insert/delete
	int client_id;   // client identifier for conflict resolution
	int seq_num;     // operation sequence number
	int origin_server_id; // server that generated this op
};

class CustomerRequest {
private:
	int customer_id;
	int order_number;
	int request_type;  // 1 - regular robot order, 2 - customer record read

public:
	CustomerRequest();
	void operator = (const CustomerRequest &request) {
		customer_id = request.customer_id;
		order_number = request.order_number;
		request_type = request.request_type;
	}
	void SetRequest(int cid, int order_num, int type);
	int GetCustomerId();
	int GetOrderNumber();
	int GetRequestType();

	int Size();

	void Marshal(char *buffer);
	void Unmarshal(char *buffer);

	bool IsValid();

	void Print();
};

class RobotInfo {
private:
	int customer_id;
	int order_number;
	int request_type;
	int engineer_id;
	int admin_id;

public:
	RobotInfo();
	void operator = (const RobotInfo &info) {
		customer_id = info.customer_id;
		order_number = info.order_number;
		request_type = info.request_type;
		engineer_id = info.engineer_id;
		admin_id = info.admin_id;
	}
	void SetInfo(int cid, int order_num, int type, int engid, int admid);
	void CopyRequest(CustomerRequest request);
	void SetEngineerId(int id);
	void SetAdminId(int id);

	int GetCustomerId();
	int GetOrderNumber();
	int GetRequestType();
	int GetEngineerId();
	int GetAdminId();

	int Size();

	void Marshal(char *buffer);
	void Unmarshal(char *buffer);

	bool IsValid();

	void Print();
};

class CustomerRecord {
private:
	int customer_id;
	int last_order;

public:
	CustomerRecord();
	void operator = (const CustomerRecord &record) {
		customer_id = record.customer_id;
		last_order = record.last_order;
	}
	void SetRecord(int cid, int last);
	int GetCustomerId();
	int GetLastOrder();

	int Size();

	void Marshal(char *buffer);
	void Unmarshal(char *buffer);

	bool IsValid();

	void Print();
};

// Document request from client
class DocumentRequest {
private:
	int client_id;
	int operation_type;  // 1 - insert, 2 - delete, 3 - read entire document
	int position;        // position in document for insert/delete
	char character;      // character to insert/delete

public:
	DocumentRequest();
	void operator = (const DocumentRequest &request) {
		client_id = request.client_id;
		operation_type = request.operation_type;
		position = request.position;
		character = request.character;
	}
	void SetRequest(int cid, int op_type, int pos, char ch);
	int GetClientId();
	int GetOperationType();
	int GetPosition();
	char GetCharacter();

	int Size();

	void Marshal(char *buffer);
	void Unmarshal(char *buffer);

	bool IsValid();

	void Print();
};

// Document content response - sent from server to client
class DocumentContent {
private:
	int doc_length;
	char content[1024];  // Maximum document size for simplicity
	int server_id;
	int primary_hint;

public:
	DocumentContent();
	void operator = (const DocumentContent &doc) {
		doc_length = doc.doc_length;
		memcpy(content, doc.content, sizeof(content));
		server_id = doc.server_id;
		primary_hint = doc.primary_hint;
	}
	void SetContent(const char* doc_content, int length);
	void SetContent(const std::string& doc_content);
	int GetLength();
	const char* GetContent();
	std::string GetContentString();
	void SetServerId(int id);
	int GetServerId() const;
	void SetPrimaryHint(int id);
	int GetPrimaryHint() const;

	int Size();

	void Marshal(char *buffer);
	void Unmarshal(char *buffer);

	bool IsValid();

	void Print();
};

// Identification message - sent first by client or PFA to identify themselves
class IdentityMsg {
private:
	int id_type;  // 0 = customer, 1 = PFA (Production Factory Admin)

public:
	IdentityMsg();
	void SetIdentity(int type);
	int GetIdentityType();

	int Size();

	void Marshal(char *buffer);
	void Unmarshal(char *buffer);

	void Print();
};

// Replication request sent from PFA to IFA
class ReplicationRequest {
private:
	int primary_id;
	int committed_index;
	int last_index;
	MapOp op;

public:
	ReplicationRequest();
	void SetRequest(int prim_id, int commit_idx, int last_idx, MapOp operation);
	int GetPrimaryId();
	int GetCommittedIndex();
	int GetLastIndex();
	MapOp GetMapOp();

	int Size();

	void Marshal(char *buffer);
	void Unmarshal(char *buffer);

	void Print();
};

// Replication response sent from IFA to PFA
class ReplicationResponse {
private:
	int success;  // 1 = success, 0 = failure

public:
	ReplicationResponse();
	void SetSuccess(int s);
	int GetSuccess();

	int Size();

	void Marshal(char *buffer);
	void Unmarshal(char *buffer);

	void Print();
};

// Document replication request sent from PFA to IFA (for document operations)
class DocumentReplicationRequest {
private:
	int primary_id;
	int committed_index;
	int last_index;
	DocOp op;

public:
	DocumentReplicationRequest();
	void SetRequest(int prim_id, int commit_idx, int last_idx, DocOp operation);
	int GetPrimaryId();
	int GetCommittedIndex();
	int GetLastIndex();
	DocOp GetDocOp();

	int Size();

	void Marshal(char *buffer);
	void Unmarshal(char *buffer);

	void Print();
};

// Server discovery - tells client about all servers for failover
#define MAX_SERVERS 5
struct ServerInfo {
	int server_id;
	char ip[32];
	int port;
};

class ServerListResponse {
private:
	int num_servers;
	ServerInfo servers[MAX_SERVERS];

public:
	ServerListResponse();
	void AddServer(int id, std::string ip, int port);
	int GetNumServers();
	ServerInfo GetServer(int index);
	
	int Size();
	void Marshal(char *buffer);
	void Unmarshal(char *buffer);
	void Print();
};

#endif // #ifndef __MESSAGES_H__

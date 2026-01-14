#include <cstring>
#include <iostream>
#include <ctime>

#include <arpa/inet.h>
#include "Messages.h"

// CustomerRequest implementation
CustomerRequest::CustomerRequest() {
	customer_id = -1;
	order_number = -1;
	request_type = -1;
}

void CustomerRequest::SetRequest(int id, int number, int type) {
	customer_id = id;
	order_number = number;
	request_type = type;
}

int CustomerRequest::GetCustomerId() { return customer_id; }
int CustomerRequest::GetOrderNumber() { return order_number; }
int CustomerRequest::GetRequestType() { return request_type; }

int CustomerRequest::Size() {
	return sizeof(customer_id) + sizeof(order_number) + sizeof(request_type);
}

void CustomerRequest::Marshal(char *buffer) {
	int net_customer_id = htonl(customer_id);
	int net_order_number = htonl(order_number);
	int net_request_type = htonl(request_type);
	int offset = 0;
	memcpy(buffer + offset, &net_customer_id, sizeof(net_customer_id));
	offset += sizeof(net_customer_id);
	memcpy(buffer + offset, &net_order_number, sizeof(net_order_number));
	offset += sizeof(net_order_number);
	memcpy(buffer + offset, &net_request_type, sizeof(net_request_type));
}

void CustomerRequest::Unmarshal(char *buffer) {
	int net_customer_id;
	int net_order_number;
	int net_request_type;
	int offset = 0;
	memcpy(&net_customer_id, buffer + offset, sizeof(net_customer_id));
	offset += sizeof(net_customer_id);
	memcpy(&net_order_number, buffer + offset, sizeof(net_order_number));
	offset += sizeof(net_order_number);
	memcpy(&net_request_type, buffer + offset, sizeof(net_request_type));

	customer_id = ntohl(net_customer_id);
	order_number = ntohl(net_order_number);
	request_type = ntohl(net_request_type);
}

bool CustomerRequest::IsValid() {
	return (customer_id != -1);
}

void CustomerRequest::Print() {
	std::cout << "id " << customer_id << " ";
	std::cout << "num " << order_number << " ";
	std::cout << "type " << request_type << std::endl;
}

// RobotInfo implementation
RobotInfo::RobotInfo() {
	customer_id = -1;
	order_number = -1;
	request_type = -1;
	engineer_id = -1;
	admin_id = -1;
}

void RobotInfo::SetInfo(int id, int number, int type, int engid, int admid) {
	customer_id = id;
	order_number = number;
	request_type = type;
	engineer_id = engid;
	admin_id = admid;
}

void RobotInfo::CopyRequest(CustomerRequest request) {
	customer_id = request.GetCustomerId();
	order_number = request.GetOrderNumber();
	request_type = request.GetRequestType();
}

void RobotInfo::SetEngineerId(int id) { engineer_id = id; }
void RobotInfo::SetAdminId(int id) { admin_id = id; }

int RobotInfo::GetCustomerId() { return customer_id; }
int RobotInfo::GetOrderNumber() { return order_number; }
int RobotInfo::GetRequestType() { return request_type; }
int RobotInfo::GetEngineerId() { return engineer_id; }
int RobotInfo::GetAdminId() { return admin_id; }

int RobotInfo::Size() {
	return sizeof(customer_id) + sizeof(order_number) + sizeof(request_type)
		+ sizeof(engineer_id) + sizeof(admin_id);
}

void RobotInfo::Marshal(char *buffer) {
	int net_customer_id = htonl(customer_id);
	int net_order_number = htonl(order_number);
	int net_request_type = htonl(request_type);
	int net_engineer_id = htonl(engineer_id);
	int net_admin_id = htonl(admin_id);
	int offset = 0;

	memcpy(buffer + offset, &net_customer_id, sizeof(net_customer_id));
	offset += sizeof(net_customer_id);
	memcpy(buffer + offset, &net_order_number, sizeof(net_order_number));
	offset += sizeof(net_order_number);
	memcpy(buffer + offset, &net_request_type, sizeof(net_request_type));
	offset += sizeof(net_request_type);
	memcpy(buffer + offset, &net_engineer_id, sizeof(net_engineer_id));
	offset += sizeof(net_engineer_id);
	memcpy(buffer + offset, &net_admin_id, sizeof(net_admin_id));

}

void RobotInfo::Unmarshal(char *buffer) {
	int net_customer_id;
	int net_order_number;
	int net_request_type;
	int net_engineer_id;
	int net_admin_id;
	int offset = 0;

	memcpy(&net_customer_id, buffer + offset, sizeof(net_customer_id));
	offset += sizeof(net_customer_id);
	memcpy(&net_order_number, buffer + offset, sizeof(net_order_number));
	offset += sizeof(net_order_number);
	memcpy(&net_request_type, buffer + offset, sizeof(net_request_type));
	offset += sizeof(net_request_type);
	memcpy(&net_engineer_id, buffer + offset, sizeof(net_engineer_id));
	offset += sizeof(net_engineer_id);
	memcpy(&net_admin_id, buffer + offset, sizeof(net_admin_id));

	customer_id = ntohl(net_customer_id);
	order_number = ntohl(net_order_number);
	request_type = ntohl(net_request_type);
	engineer_id = ntohl(net_engineer_id);
	admin_id = ntohl(net_admin_id);
}

bool RobotInfo::IsValid() {
	return (customer_id != -1);
}

void RobotInfo::Print() {
	std::cout << "id " << customer_id << " ";
	std::cout << "num " << order_number << " ";
	std::cout << "type " << request_type << " ";
	std::cout << "engid " << engineer_id << " ";
	std::cout << "admid " << admin_id << std::endl;
}

// CustomerRecord implementation
CustomerRecord::CustomerRecord() {
	customer_id = -1;
	last_order = -1;
}

void CustomerRecord::SetRecord(int cid, int last) {
	customer_id = cid;
	last_order = last;
}

int CustomerRecord::GetCustomerId() { return customer_id; }
int CustomerRecord::GetLastOrder() { return last_order; }

int CustomerRecord::Size() {
	return sizeof(customer_id) + sizeof(last_order);
}

void CustomerRecord::Marshal(char *buffer) {
	int net_customer_id = htonl(customer_id);
	int net_last_order = htonl(last_order);
	int offset = 0;
	memcpy(buffer + offset, &net_customer_id, sizeof(net_customer_id));
	offset += sizeof(net_customer_id);
	memcpy(buffer + offset, &net_last_order, sizeof(net_last_order));
}

void CustomerRecord::Unmarshal(char *buffer) {
	int net_customer_id;
	int net_last_order;
	int offset = 0;
	memcpy(&net_customer_id, buffer + offset, sizeof(net_customer_id));
	offset += sizeof(net_customer_id);
	memcpy(&net_last_order, buffer + offset, sizeof(net_last_order));

	customer_id = ntohl(net_customer_id);
	last_order = ntohl(net_last_order);
}

bool CustomerRecord::IsValid() {
	return (customer_id != -1);
}

void CustomerRecord::Print() {
	std::cout << "id " << customer_id << " ";
	std::cout << "last order " << last_order << std::endl;
}

// IdentityMsg implementation
IdentityMsg::IdentityMsg() {
	id_type = -1;
}

void IdentityMsg::SetIdentity(int type) {
	id_type = type;
}

int IdentityMsg::GetIdentityType() {
	return id_type;
}

int IdentityMsg::Size() {
	return sizeof(id_type);
}

void IdentityMsg::Marshal(char *buffer) {
	int net_id_type = htonl(id_type);
	memcpy(buffer, &net_id_type, sizeof(net_id_type));
}

void IdentityMsg::Unmarshal(char *buffer) {
	int net_id_type;
	memcpy(&net_id_type, buffer, sizeof(net_id_type));
	id_type = ntohl(net_id_type);
}

void IdentityMsg::Print() {
	std::cout << "Identity type: " << id_type << std::endl;
}

// ReplicationRequest implementation
ReplicationRequest::ReplicationRequest() {
	primary_id = -1;
	committed_index = -1;
	last_index = -1;
	op.opcode = -1;
	op.arg1 = -1;
	op.arg2 = -1;
}

void ReplicationRequest::SetRequest(int prim_id, int commit_idx, int last_idx, MapOp operation) {
	primary_id = prim_id;
	committed_index = commit_idx;
	last_index = last_idx;
	op = operation;
}

int ReplicationRequest::GetPrimaryId() { return primary_id; }
int ReplicationRequest::GetCommittedIndex() { return committed_index; }
int ReplicationRequest::GetLastIndex() { return last_index; }
MapOp ReplicationRequest::GetMapOp() { return op; }

int ReplicationRequest::Size() {
	return sizeof(primary_id) + sizeof(committed_index) + sizeof(last_index) 
	       + sizeof(op.opcode) + sizeof(op.arg1) + sizeof(op.arg2);
}

void ReplicationRequest::Marshal(char *buffer) {
	int net_primary_id = htonl(primary_id);
	int net_committed_index = htonl(committed_index);
	int net_last_index = htonl(last_index);
	int net_opcode = htonl(op.opcode);
	int net_arg1 = htonl(op.arg1);
	int net_arg2 = htonl(op.arg2);
	int offset = 0;
	
	memcpy(buffer + offset, &net_primary_id, sizeof(net_primary_id));
	offset += sizeof(net_primary_id);
	memcpy(buffer + offset, &net_committed_index, sizeof(net_committed_index));
	offset += sizeof(net_committed_index);
	memcpy(buffer + offset, &net_last_index, sizeof(net_last_index));
	offset += sizeof(net_last_index);
	memcpy(buffer + offset, &net_opcode, sizeof(net_opcode));
	offset += sizeof(net_opcode);
	memcpy(buffer + offset, &net_arg1, sizeof(net_arg1));
	offset += sizeof(net_arg1);
	memcpy(buffer + offset, &net_arg2, sizeof(net_arg2));
}

void ReplicationRequest::Unmarshal(char *buffer) {
	int net_primary_id;
	int net_committed_index;
	int net_last_index;
	int net_opcode;
	int net_arg1;
	int net_arg2;
	int offset = 0;
	
	memcpy(&net_primary_id, buffer + offset, sizeof(net_primary_id));
	offset += sizeof(net_primary_id);
	memcpy(&net_committed_index, buffer + offset, sizeof(net_committed_index));
	offset += sizeof(net_committed_index);
	memcpy(&net_last_index, buffer + offset, sizeof(net_last_index));
	offset += sizeof(net_last_index);
	memcpy(&net_opcode, buffer + offset, sizeof(net_opcode));
	offset += sizeof(net_opcode);
	memcpy(&net_arg1, buffer + offset, sizeof(net_arg1));
	offset += sizeof(net_arg1);
	memcpy(&net_arg2, buffer + offset, sizeof(net_arg2));
	
	primary_id = ntohl(net_primary_id);
	committed_index = ntohl(net_committed_index);
	last_index = ntohl(net_last_index);
	op.opcode = ntohl(net_opcode);
	op.arg1 = ntohl(net_arg1);
	op.arg2 = ntohl(net_arg2);
}

void ReplicationRequest::Print() {
	std::cout << "ReplicationRequest: primary_id=" << primary_id 
	          << " committed_idx=" << committed_index 
	          << " last_idx=" << last_index 
	          << " op={" << op.opcode << "," << op.arg1 << "," << op.arg2 << "}" << std::endl;
}

// ReplicationResponse implementation
ReplicationResponse::ReplicationResponse() {
	success = 0;
}

void ReplicationResponse::SetSuccess(int s) {
	success = s;
}

int ReplicationResponse::GetSuccess() {
	return success;
}

int ReplicationResponse::Size() {
	return sizeof(success);
}

void ReplicationResponse::Marshal(char *buffer) {
	int net_success = htonl(success);
	memcpy(buffer, &net_success, sizeof(net_success));
}

void ReplicationResponse::Unmarshal(char *buffer) {
	int net_success;
	memcpy(&net_success, buffer, sizeof(net_success));
	success = ntohl(net_success);
}

void ReplicationResponse::Print() {
	std::cout << "ReplicationResponse: success=" << success << std::endl;
}

// DocumentRequest implementation
DocumentRequest::DocumentRequest() {
	client_id = -1;
	operation_type = -1;
	position = -1;
	character = '\0';
}

void DocumentRequest::SetRequest(int cid, int op_type, int pos, char ch) {
	client_id = cid;
	operation_type = op_type;
	position = pos;
	character = ch;
}

int DocumentRequest::GetClientId() { return client_id; }
int DocumentRequest::GetOperationType() { return operation_type; }
int DocumentRequest::GetPosition() { return position; }
char DocumentRequest::GetCharacter() { return character; }

int DocumentRequest::Size() {
	return sizeof(client_id) + sizeof(operation_type) + sizeof(position) + sizeof(character);
}

void DocumentRequest::Marshal(char *buffer) {
	int net_client_id = htonl(client_id);
	int net_operation_type = htonl(operation_type);
	int net_position = htonl(position);
	int offset = 0;
	
	memcpy(buffer + offset, &net_client_id, sizeof(net_client_id));
	offset += sizeof(net_client_id);
	memcpy(buffer + offset, &net_operation_type, sizeof(net_operation_type));
	offset += sizeof(net_operation_type);
	memcpy(buffer + offset, &net_position, sizeof(net_position));
	offset += sizeof(net_position);
	memcpy(buffer + offset, &character, sizeof(character));
}

void DocumentRequest::Unmarshal(char *buffer) {
	int net_client_id;
	int net_operation_type;
	int net_position;
	int offset = 0;
	
	memcpy(&net_client_id, buffer + offset, sizeof(net_client_id));
	offset += sizeof(net_client_id);
	memcpy(&net_operation_type, buffer + offset, sizeof(net_operation_type));
	offset += sizeof(net_operation_type);
	memcpy(&net_position, buffer + offset, sizeof(net_position));
	offset += sizeof(net_position);
	memcpy(&character, buffer + offset, sizeof(character));
	
	client_id = ntohl(net_client_id);
	operation_type = ntohl(net_operation_type);
	position = ntohl(net_position);
}

bool DocumentRequest::IsValid() {
	return (client_id != -1 && operation_type > 0);
}

void DocumentRequest::Print() {
	std::cout << "DocumentRequest: client_id=" << client_id 
	          << " op_type=" << operation_type 
	          << " position=" << position 
	          << " character='" << character << "'" << std::endl;
}

// DocumentContent implementation
DocumentContent::DocumentContent() {
	// Default to invalid state so callers can detect failed operations
	doc_length = -1;
	memset(content, 0, sizeof(content));
	server_id = -1;
	primary_hint = -1;
}

void DocumentContent::SetContent(const char* doc_content, int length) {
	doc_length = (length < 1024) ? length : 1023;
	memcpy(content, doc_content, doc_length);
	content[doc_length] = '\0';
	// keeping server_id and primary_hint as is
}

void DocumentContent::SetContent(const std::string& doc_content) {
	doc_length = (doc_content.length() < 1024) ? doc_content.length() : 1023;
	memcpy(content, doc_content.c_str(), doc_length);
	content[doc_length] = '\0';
	// keeping server_id and primary_hint as is
}

int DocumentContent::GetLength() {
	return doc_length;
}

const char* DocumentContent::GetContent() {
	return content;
}

std::string DocumentContent::GetContentString() {
	return std::string(content, doc_length);
}

void DocumentContent::SetServerId(int id) {
	server_id = id;
}

int DocumentContent::GetServerId() const {
	return server_id;
}

void DocumentContent::SetPrimaryHint(int id) {
	primary_hint = id;
}

int DocumentContent::GetPrimaryHint() const {
	return primary_hint;
}

int DocumentContent::Size() {
	return sizeof(doc_length) + sizeof(content) + sizeof(server_id) + sizeof(primary_hint);
}

void DocumentContent::Marshal(char *buffer) {
	int net_doc_length = htonl(doc_length);
	int offset = 0;
	
	memcpy(buffer + offset, &net_doc_length, sizeof(net_doc_length));
	offset += sizeof(net_doc_length);
	memcpy(buffer + offset, content, sizeof(content));
	offset += sizeof(content);
	int net_server = htonl(server_id);
	memcpy(buffer + offset, &net_server, sizeof(net_server));
	offset += sizeof(net_server);
	int net_hint = htonl(primary_hint);
	memcpy(buffer + offset, &net_hint, sizeof(net_hint));
}

void DocumentContent::Unmarshal(char *buffer) {
	int net_doc_length;
	int offset = 0;
	
	memcpy(&net_doc_length, buffer + offset, sizeof(net_doc_length));
	offset += sizeof(net_doc_length);
	memcpy(content, buffer + offset, sizeof(content));
	offset += sizeof(content);
	int net_server;
	memcpy(&net_server, buffer + offset, sizeof(net_server));
	offset += sizeof(net_server);
	int net_hint;
	memcpy(&net_hint, buffer + offset, sizeof(net_hint));
	
	doc_length = ntohl(net_doc_length);
	server_id = ntohl(net_server);
	primary_hint = ntohl(net_hint);
}

bool DocumentContent::IsValid() {
	return (doc_length >= 0 && doc_length < 1024);
}

void DocumentContent::Print() {
	std::cout << "DocumentContent: length=" << doc_length 
	          << " content=\"" << std::string(content, doc_length) << "\"" << std::endl;
}

// DocumentReplicationRequest implementation
DocumentReplicationRequest::DocumentReplicationRequest() {
	primary_id = -1;
	committed_index = -1;
	last_index = -1;
	op.opcode = -1;
	op.position = -1;
	op.character = '\0';
	op.client_id = -1;
	op.seq_num = -1;
	op.origin_server_id = -1;
}

void DocumentReplicationRequest::SetRequest(int prim_id, int commit_idx, int last_idx, DocOp operation) {
	primary_id = prim_id;
	committed_index = commit_idx;
	last_index = last_idx;
	op = operation;
}

int DocumentReplicationRequest::GetPrimaryId() { return primary_id; }
int DocumentReplicationRequest::GetCommittedIndex() { return committed_index; }
int DocumentReplicationRequest::GetLastIndex() { return last_index; }
DocOp DocumentReplicationRequest::GetDocOp() { return op; }

int DocumentReplicationRequest::Size() {
	return sizeof(primary_id) + sizeof(committed_index) + sizeof(last_index) 
	       + sizeof(op.opcode) + sizeof(op.position) + sizeof(op.character)
	       + sizeof(op.client_id) + sizeof(op.seq_num) + sizeof(op.origin_server_id);
}

void DocumentReplicationRequest::Marshal(char *buffer) {
	int net_primary_id = htonl(primary_id);
	int net_committed_index = htonl(committed_index);
	int net_last_index = htonl(last_index);
	int net_opcode = htonl(op.opcode);
	int net_position = htonl(op.position);
	int net_client_id = htonl(op.client_id);
	int net_seq_num = htonl(op.seq_num);
	int net_origin = htonl(op.origin_server_id);
	int offset = 0;
	
	memcpy(buffer + offset, &net_primary_id, sizeof(net_primary_id));
	offset += sizeof(net_primary_id);
	memcpy(buffer + offset, &net_committed_index, sizeof(net_committed_index));
	offset += sizeof(net_committed_index);
	memcpy(buffer + offset, &net_last_index, sizeof(net_last_index));
	offset += sizeof(net_last_index);
	memcpy(buffer + offset, &net_opcode, sizeof(net_opcode));
	offset += sizeof(net_opcode);
	memcpy(buffer + offset, &net_position, sizeof(net_position));
	offset += sizeof(net_position);
	memcpy(buffer + offset, &op.character, sizeof(op.character));
	offset += sizeof(op.character);
	memcpy(buffer + offset, &net_client_id, sizeof(net_client_id));
	offset += sizeof(net_client_id);
	memcpy(buffer + offset, &net_seq_num, sizeof(net_seq_num));
	offset += sizeof(net_seq_num);
	memcpy(buffer + offset, &net_origin, sizeof(net_origin));
}

void DocumentReplicationRequest::Unmarshal(char *buffer) {
	int net_primary_id;
	int net_committed_index;
	int net_last_index;
	int net_opcode;
	int net_position;
	int net_client_id;
	int net_seq_num;
	int net_origin;
	int offset = 0;
	
	memcpy(&net_primary_id, buffer + offset, sizeof(net_primary_id));
	offset += sizeof(net_primary_id);
	memcpy(&net_committed_index, buffer + offset, sizeof(net_committed_index));
	offset += sizeof(net_committed_index);
	memcpy(&net_last_index, buffer + offset, sizeof(net_last_index));
	offset += sizeof(net_last_index);
	memcpy(&net_opcode, buffer + offset, sizeof(net_opcode));
	offset += sizeof(net_opcode);
	memcpy(&net_position, buffer + offset, sizeof(net_position));
	offset += sizeof(net_position);
	memcpy(&op.character, buffer + offset, sizeof(op.character));
	offset += sizeof(op.character);
	memcpy(&net_client_id, buffer + offset, sizeof(net_client_id));
	offset += sizeof(net_client_id);
	memcpy(&net_seq_num, buffer + offset, sizeof(net_seq_num));
	offset += sizeof(net_seq_num);
	memcpy(&net_origin, buffer + offset, sizeof(net_origin));
	
	primary_id = ntohl(net_primary_id);
	committed_index = ntohl(net_committed_index);
	last_index = ntohl(net_last_index);
	op.opcode = ntohl(net_opcode);
	op.position = ntohl(net_position);
	op.client_id = ntohl(net_client_id);
	op.seq_num = ntohl(net_seq_num);
	op.origin_server_id = ntohl(net_origin);
}

void DocumentReplicationRequest::Print() {
	std::cout << "DocumentReplicationRequest: primary_id=" << primary_id 
	          << " committed_idx=" << committed_index 
	          << " last_idx=" << last_index 
	          << " op={opcode=" << op.opcode << ", pos=" << op.position 
	          << ", char='" << op.character << "', client=" << op.client_id 
	          << ", seq=" << op.seq_num << "}" << std::endl;
}

// ServerListResponse implementation
ServerListResponse::ServerListResponse() {
	num_servers = 0;
	memset(servers, 0, sizeof(servers));
}

void ServerListResponse::AddServer(int id, std::string ip, int port) {
	if (num_servers < MAX_SERVERS) {
		servers[num_servers].server_id = id;
		strncpy(servers[num_servers].ip, ip.c_str(), 31);
		servers[num_servers].ip[31] = '\0';
		servers[num_servers].port = port;
		num_servers++;
	}
}

int ServerListResponse::GetNumServers() {
	return num_servers;
}

ServerInfo ServerListResponse::GetServer(int index) {
	return servers[index];
}

int ServerListResponse::Size() {
	// num_servers + array of ServerInfo structs
	return sizeof(num_servers) + MAX_SERVERS * (sizeof(int) + 32 + sizeof(int));
}

void ServerListResponse::Marshal(char *buffer) {
	int net_num_servers = htonl(num_servers);
	int offset = 0;
	
	memcpy(buffer + offset, &net_num_servers, sizeof(net_num_servers));
	offset += sizeof(net_num_servers);
	
	for (int i = 0; i < MAX_SERVERS; i++) {
		int net_id = htonl(servers[i].server_id);
		int net_port = htonl(servers[i].port);
		
		memcpy(buffer + offset, &net_id, sizeof(net_id));
		offset += sizeof(net_id);
		memcpy(buffer + offset, servers[i].ip, 32);
		offset += 32;
		memcpy(buffer + offset, &net_port, sizeof(net_port));
		offset += sizeof(net_port);
	}
}

void ServerListResponse::Unmarshal(char *buffer) {
	int net_num_servers;
	int offset = 0;
	
	memcpy(&net_num_servers, buffer + offset, sizeof(net_num_servers));
	offset += sizeof(net_num_servers);
	num_servers = ntohl(net_num_servers);
	
	for (int i = 0; i < MAX_SERVERS; i++) {
		int net_id, net_port;
		
		memcpy(&net_id, buffer + offset, sizeof(net_id));
		offset += sizeof(net_id);
		memcpy(servers[i].ip, buffer + offset, 32);
		offset += 32;
		memcpy(&net_port, buffer + offset, sizeof(net_port));
		offset += sizeof(net_port);
		
		servers[i].server_id = ntohl(net_id);
		servers[i].port = ntohl(net_port);
	}
}

void ServerListResponse::Print() {
	std::cout << "ServerListResponse: " << num_servers << " servers" << std::endl;
	for (int i = 0; i < num_servers; i++) {
		std::cout << "  Server " << servers[i].server_id << ": " 
		          << servers[i].ip << ":" << servers[i].port << std::endl;
	}
}

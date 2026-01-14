#include "ServerStub.h"

ServerStub::ServerStub() {}

void ServerStub::Init(std::unique_ptr<ServerSocket> socket) {
	this->socket = std::move(socket);
}

IdentityMsg ServerStub::ReceiveIdentity() {
	char buffer[32];
	IdentityMsg id_msg;
	if (socket->Recv(buffer, id_msg.Size(), 0)) {
		id_msg.Unmarshal(buffer);
	}
	return id_msg;
}

CustomerRequest ServerStub::ReceiveRequest() {
	char buffer[32];
	CustomerRequest request;
	if (socket->Recv(buffer, request.Size(), 0)) {
		request.Unmarshal(buffer);
	}
	return request;	
}

int ServerStub::ShipRobot(RobotInfo info) {
	char buffer[32];
	info.Marshal(buffer);
	return socket->Send(buffer, info.Size(), 0);
}

int ServerStub::ReturnRecord(CustomerRecord record) {
	char buffer[32];
	record.Marshal(buffer);
	return socket->Send(buffer, record.Size(), 0);
}

ReplicationRequest ServerStub::ReceiveReplicationRequest() {
	char buffer[64];
	ReplicationRequest req;
	if (socket->Recv(buffer, req.Size(), 0)) {
		req.Unmarshal(buffer);
	}
	return req;
}

int ServerStub::SendReplicationResponse(ReplicationResponse resp) {
	char buffer[32];
	resp.Marshal(buffer);
	return socket->Send(buffer, resp.Size(), 0);
}

// Document operations implementation
DocumentRequest ServerStub::ReceiveDocumentRequest() {
	char buffer[256];
	DocumentRequest request;
	if (socket->Recv(buffer, request.Size(), 0)) {
		request.Unmarshal(buffer);
	}
	return request;
}

int ServerStub::SendDocumentContent(DocumentContent content) {
	char buffer[2048];
	content.Marshal(buffer);
	return socket->Send(buffer, content.Size(), 0);
}

// Document replication implementation
DocumentReplicationRequest ServerStub::ReceiveDocumentReplicationRequest() {
	char buffer[128];
	DocumentReplicationRequest req;
	if (socket->Recv(buffer, req.Size(), 0)) {
		req.Unmarshal(buffer);
	}
	return req;
}

int ServerStub::SendDocumentReplicationRequest(DocumentReplicationRequest req) {
	char buffer[128];
	req.Marshal(buffer);
	return socket->Send(buffer, req.Size(), 0);
}

int ServerStub::SendServerList(ServerListResponse list) {
	char buffer[2048];  
	list.Marshal(buffer);
	return socket->Send(buffer, list.Size(), 0);
}


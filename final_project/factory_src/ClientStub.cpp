#include "ClientStub.h"
#include "DocOpCodes.h"

ClientStub::ClientStub() {
	identity_sent = false;
}

int ClientStub::Init(std::string ip, int port) {
	int result = socket.Init(ip, port);
	if (result) {
		// Send identification message (0 = customer)
		IdentityMsg id_msg;
		id_msg.SetIdentity(0);
		char buffer[32];
		id_msg.Marshal(buffer);
		if (socket.Send(buffer, id_msg.Size(), 0)) {
			identity_sent = true;
		} else {
			// Failed to send identity, close socket
			socket.Close();
			return 0;
		}
	}
	return result;	
}

int ClientStub::Init(std::string ip, int port, ServerListResponse& server_list) {
	int result = socket.Init(ip, port);
	
	if (result) {
		// Send identification message (0 = customer)
		IdentityMsg id_msg;
		id_msg.SetIdentity(0);
		char buffer[2048];  
		id_msg.Marshal(buffer);
		
		if (socket.Send(buffer, id_msg.Size(), 0)) {
			identity_sent = true;
			server_list = ReceiveServerList();
			
			// Verify we got something
			if (server_list.GetNumServers() < 0) {
				socket.Close();
				return 0;
			}
		} else {
			// Failed to send identity, close socket
			socket.Close();
			return 0;
		}
	}
	
	return result;	
}

RobotInfo ClientStub::Order(CustomerRequest request) {
	RobotInfo info;
	char buffer[32];
	int size;
	request.Marshal(buffer);
	size = request.Size();
	if (socket.Send(buffer, size, 0)) {
		size = info.Size();
		if (socket.Recv(buffer, size, 0)) {
			info.Unmarshal(buffer);
		} 
	}
	return info;
}

CustomerRecord ClientStub::ReadRecord(CustomerRequest request) {
	CustomerRecord record;
	char buffer[32];
	int size;
	request.Marshal(buffer);
	size = request.Size();
	if (socket.Send(buffer, size, 0)) {
		size = record.Size();
		if (socket.Recv(buffer, size, 0)) {
			record.Unmarshal(buffer);
		}
	}
	return record;
}

// Document operations implementation
DocumentContent ClientStub::SendDocumentRequest(DocumentRequest request) {
	DocumentContent content;
	char buffer[2048];
	int size;
	
	request.Marshal(buffer);
	size = request.Size();
	
	if (socket.Send(buffer, size, 0)) {
		size = content.Size();
		if (socket.Recv(buffer, size, 0)) {
			content.Unmarshal(buffer);
		}
	}
	
	return content;
}

bool ClientStub::InsertCharacter(int client_id, int position, char character) {
	DocumentRequest request;
	request.SetRequest(client_id, DOC_OP_INSERT, position, character);
	
	DocumentContent response = SendDocumentRequest(request);
	return response.IsValid();
}

bool ClientStub::DeleteCharacter(int client_id, int position) {
	DocumentRequest request;
	request.SetRequest(client_id, DOC_OP_DELETE, position, '\0');
	
	DocumentContent response = SendDocumentRequest(request);
	return response.IsValid();
}

DocumentContent ClientStub::ReadDocument(int client_id) {
	DocumentRequest request;
	request.SetRequest(client_id, DOC_OP_READ, 0, '\0');
	
	return SendDocumentRequest(request);
}

ServerListResponse ClientStub::ReceiveServerList() {
	char buffer[2048];
	ServerListResponse list;
	if (socket.Recv(buffer, list.Size(), 0)) {
		list.Unmarshal(buffer);
	}
	return list;
}

void ClientStub::Close() {
	socket.Close();
	identity_sent = false;
}


#ifndef __CLIENT_STUB_H__
#define __CLIENT_STUB_H__

#include <string>

#include "ClientSocket.h"
#include "Messages.h"

class ClientStub {
private:
	ClientSocket socket;
	bool identity_sent;
public:
	ClientStub();
	int Init(std::string ip, int port);
	int Init(std::string ip, int port, ServerListResponse& server_list);  // Overload that receives server list
	RobotInfo Order(CustomerRequest request);
	CustomerRecord ReadRecord(CustomerRequest request);
	
	// Document operations
	DocumentContent SendDocumentRequest(DocumentRequest request);
	bool InsertCharacter(int client_id, int position, char character);
	bool DeleteCharacter(int client_id, int position);
	DocumentContent ReadDocument(int client_id);
	
	// Server discovery
	ServerListResponse ReceiveServerList();
	
	// Connection management
	void Close();
};


#endif // end of #ifndef __CLIENT_STUB_H__

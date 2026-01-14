#ifndef __SERVER_STUB_H__
#define __SERVER_STUB_H__

#include <memory>

#include "ServerSocket.h"
#include "Messages.h"

class ServerStub {
private:
	std::unique_ptr<ServerSocket> socket;
public:
	ServerStub();
	void Init(std::unique_ptr<ServerSocket> socket);
	IdentityMsg ReceiveIdentity();
	CustomerRequest ReceiveRequest();
	int ShipRobot(RobotInfo info);
	int ReturnRecord(CustomerRecord record);
	ReplicationRequest ReceiveReplicationRequest();
	int SendReplicationResponse(ReplicationResponse resp);
	
	// Document operations
	DocumentRequest ReceiveDocumentRequest();
	int SendDocumentContent(DocumentContent content);
	
	// Document replication
	DocumentReplicationRequest ReceiveDocumentReplicationRequest();
	int SendDocumentReplicationRequest(DocumentReplicationRequest req);
	
	// Server discovery
	int SendServerList(ServerListResponse list);
};

#endif // end of #ifndef __SERVER_STUB_H__

#ifndef __DOCUMENTSTATE_H__
#define __DOCUMENTSTATE_H__

#include <string>
#include <vector>
#include <mutex>
#include "Messages.h"

// Class to manage the document state and apply operations
class DocumentState {
private:
	std::string document;              
	std::vector<DocOp> operation_log;  
	std::mutex doc_lock;               
	int next_seq_num;                  

public:
	DocumentState();
	
	// Apply a document operation (insert or delete)
	bool ApplyOperation(const DocOp& op);
	
	// Create a DocOp from a request
	DocOp CreateDocOp(int opcode, int position, char character, int client_id);
	
	// Get current document length
	int GetDocumentLength();
	
	// Get a copy of the document (thread-safe)
	std::string GetDocumentCopy();
	
	// Get operation log
	const std::vector<DocOp>& GetOperationLog() const;
	
	// Clear document (for testing)
	void Clear();
	
	// Print current document state
	void Print();
	
	// Rebuild document from an existing log of operations
	void RebuildFromLog(const std::vector<DocOp>& log);
};

#endif // __DOCUMENTSTATE_H__


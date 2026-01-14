#include "DocumentState.h"
#include <iostream>
#include <ctime>
#include <algorithm>

DocumentState::DocumentState() {
	document = "";
	next_seq_num = 0;
}

DocOp DocumentState::CreateDocOp(int opcode, int position, char character, int client_id) {
	DocOp op;
	op.opcode = opcode;
	op.position = position;
	op.character = character;
	op.client_id = client_id;
	op.seq_num = next_seq_num++;
	op.origin_server_id = -1;
	return op;
}

bool DocumentState::ApplyOperation(const DocOp& op) {
	std::lock_guard<std::mutex> lock(doc_lock);
	
	if (op.opcode == 1) {  // Insert
		// Validate position
		if (op.position < 0 || op.position > (int)document.length()) {
			//std::cerr << "Invalid insert position: " << op.position 
			          //<< " (doc length: " << document.length() << ")" << std::endl;
			return false;
		}
		
		document.insert(op.position, 1, op.character);
		operation_log.push_back(op);
		next_seq_num = std::max(next_seq_num, op.seq_num + 1);
		
		/*std::cout << "Applied INSERT at position " << op.position 
		          << " char '" << op.character << "' by client " << op.client_id 
		          << " (seq=" << op.seq_num << ")" << std::endl;*/
		return true;
		
	} else if (op.opcode == 2) {  // Delete
		// Validate position
		if (op.position < 0 || op.position >= (int)document.length()) {
			//std::cerr << "Invalid delete position: " << op.position 
			          //<< " (doc length: " << document.length() << ")" << std::endl;
			return false;
		}
		
		document.erase(op.position, 1);
		operation_log.push_back(op);
		next_seq_num = std::max(next_seq_num, op.seq_num + 1);
		
		/*std::cout << "Applied DELETE at position " << op.position 
		          << " char '" << deleted_char << "' by client " << op.client_id 
		          << " (seq=" << op.seq_num << ")" << std::endl;*/
		return true;
		
	} else {
		std::cerr << "Unknown operation opcode: " << op.opcode << std::endl;
		return false;
	}
}


int DocumentState::GetDocumentLength() {
	std::lock_guard<std::mutex> lock(doc_lock);
	return document.length();
}

std::string DocumentState::GetDocumentCopy() {
	std::lock_guard<std::mutex> lock(doc_lock);
	return document;
}

const std::vector<DocOp>& DocumentState::GetOperationLog() const {
	return operation_log;
}

void DocumentState::Clear() {
	std::lock_guard<std::mutex> lock(doc_lock);
	document.clear();
	operation_log.clear();
	next_seq_num = 0;
}

void DocumentState::Print() {
	std::lock_guard<std::mutex> lock(doc_lock);
	std::cout << "=== Document State ===" << std::endl;
	std::cout << "Length: " << document.length() << std::endl;
	std::cout << "Content: \"" << document << "\"" << std::endl;
	std::cout << "Operation log size: " << operation_log.size() << std::endl;
	std::cout << "======================" << std::endl;
}

void DocumentState::RebuildFromLog(const std::vector<DocOp>& log) {
	std::lock_guard<std::mutex> lock(doc_lock);
	document.clear();
	operation_log.clear();
	next_seq_num = 0;
	
	for (const auto& op : log) {
		if (op.opcode == 1) {  // Insert
			if (op.position < 0 || op.position > (int)document.length()) {
				continue;
			}
			document.insert(op.position, 1, op.character);
		} else if (op.opcode == 2) {  // Delete
			if (op.position < 0 || op.position >= (int)document.length()) {
				continue;
			}
			document.erase(op.position, 1);
		}
		
		operation_log.push_back(op);
		if (op.seq_num >= next_seq_num) {
			next_seq_num = op.seq_num + 1;
		}
	}
}



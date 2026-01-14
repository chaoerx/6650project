#include <iostream>
#include <string>
#include <vector>
#include <termios.h>
#include <unistd.h>
#include <cstring>
#include <ctime>
#include <thread>
#include <atomic>
#include <chrono>
#include <mutex>
#include "ClientStub.h"
#include "DocOpCodes.h"

// Terminal control for raw input mode
struct termios orig_termios;

// Server endpoint structure
struct ServerEndpoint {
	std::string ip;
	int port;
	int server_id;
};

// Global variables for background refresh thread
std::atomic<bool> g_running(true);
std::string g_document;
std::mutex g_doc_mutex;
std::atomic<int> g_cursor_pos(0);
int g_client_id = 0;
std::atomic<bool> g_needs_redisplay(false);
std::atomic<long> g_last_user_activity(0);  // Timestamp of last user keystroke
std::atomic<bool> g_display_locked(false);  // Prevent background thread from interfering with display
std::atomic<bool> g_all_servers_down(false);

// Multiple server support
std::vector<ServerEndpoint> g_servers;
std::atomic<int> g_current_server_idx(0);
std::mutex g_stub_mutex;

void DisableRawMode() {
	// Restore normal screen buffer
	std::cout << "\033[?1049l" << std::flush;
	tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_termios);
}

void EnableRawMode() {
	tcgetattr(STDIN_FILENO, &orig_termios);
	atexit(DisableRawMode);
	
	struct termios raw = orig_termios;
	raw.c_lflag &= ~(ECHO | ICANON);  // Disable echo and canonical mode
	raw.c_cc[VMIN] = 1;
	raw.c_cc[VTIME] = 0;
	
	tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
	
	// Switch to alternate screen buffer (prevents scrolling of main screen)
	std::cout << "\033[?1049h" << std::flush;
}

void ClearScreen() {
	// Clear screen and move cursor to home
	std::cout << "\033[2J\033[H" << std::flush;
}

static bool AttemptConnectLocked(int target_idx, ClientStub& stub) {
	if (target_idx < 0 || target_idx >= (int)g_servers.size()) {
		return false;
	}
	ServerListResponse dummy_list;
	stub.Close();
	if (stub.Init(g_servers[target_idx].ip, g_servers[target_idx].port, dummy_list)) {
		g_current_server_idx = target_idx;
		g_all_servers_down = false;
		g_needs_redisplay = true;
		return true;
	}
	return false;
}

// Try to connect to next available server (failover)
bool TryNextServer(ClientStub& stub) {
	std::lock_guard<std::mutex> lock(g_stub_mutex);
	
	int start_idx = g_current_server_idx;
	int tried = 0;
	
	while (tried < (int)g_servers.size()) {
		int next_idx = (start_idx + 1) % g_servers.size();
		
		if (AttemptConnectLocked(next_idx, stub)) {
			return true;
		}
		
		start_idx = next_idx;
		tried++;
	}
	
	g_all_servers_down = true;
	g_needs_redisplay = true;
	return false;
}

void DisplayDocument(const std::string& doc, int cursor_pos, int client_id) {
	ClearScreen();
	std::cout << "╔═══════════════════════════════════════════════════════════════════════╗\n";
	std::cout << "║              COLLABORATIVE DOCUMENT EDITOR                             ║\n";
	std::cout << "╠═══════════════════════════════════════════════════════════════════════╣\n";
	std::cout << "║  Client: " << client_id << "  |  Length: " << doc.length() 
	          << "  |  Cursor: " << cursor_pos << "                                    ║\n";
	std::cout << "╠═══════════════════════════════════════════════════════════════════════╣\n\n";
	
	// Display document with cursor indicator
	if (doc.empty()) {
		std::cout << "[█] (empty document - start typing)\n";
	} else {
		for (size_t i = 0; i < doc.length(); i++) {
			if ((int)i == cursor_pos) {
				std::cout << "█";  // Cursor indicator
			}
			std::cout << doc[i];
		}
		if (cursor_pos == (int)doc.length()) {
			std::cout << "█";  // Cursor at end
		}
		std::cout << "\n";
	}
	
	std::cout << "\n╠═══════════════════════════════════════════════════════════════════════╣\n";
	std::cout << "║  Commands:                                                             ║\n";
	std::cout << "║    Type normally - Characters insert at cursor                        ║\n";
	std::cout << "║    Backspace    - Delete character before cursor                      ║\n";
	std::cout << "║    Ctrl+F       - Move cursor forward                                 ║\n";
	std::cout << "║    Ctrl+B       - Move cursor backward                                ║\n";
	std::cout << "║    Ctrl+A       - Move cursor to start                                ║\n";
	std::cout << "║    Ctrl+E       - Move cursor to end                                  ║\n";
	std::cout << "║    Ctrl+R       - Refresh document from server (manual)               ║\n";
	std::cout << "║    Ctrl+C       - Quit editor                                         ║\n";
	std::cout << "║                                                                        ║\n";
	std::string status;
	if (g_all_servers_down.load()) {
		status = "Status: All servers down, waiting to reconnect...";
	} else {
		int idx = g_current_server_idx.load();
		if (idx >= 0 && idx < (int)g_servers.size()) {
			status = "Status: Connected to " + g_servers[idx].ip + ":" + std::to_string(g_servers[idx].port);
		} else {
			status = "Status: Connected";
		}
	}
	if ((int)status.length() > 66) {
		status = status.substr(0, 66);
	}
	std::cout << "║  " << status << std::string(66 - status.length(), ' ') << "║\n";
	std::cout << "║  ⚡ Auto-refresh: Updates when idle (3+ sec without typing)           ║\n";
	std::cout << "╚═══════════════════════════════════════════════════════════════════════╝\n";
	std::cout << std::flush;
}

void SyncLocalDocument(std::string& doc, int& cursor_pos) {
	g_doc_mutex.lock();
	doc = g_document;
	cursor_pos = g_cursor_pos;
	if (cursor_pos > (int)doc.length()) {
		cursor_pos = doc.length();
	}
	g_doc_mutex.unlock();
}

void RenderDocument(const std::string& doc, int cursor_pos, int client_id) {
	g_display_locked = true;
	DisplayDocument(doc, cursor_pos, client_id);
	g_display_locked = false;
}


bool ConnectToServerId(int server_id, ClientStub& stub) {
	if (server_id < 0) {
		return false;
	}
	std::lock_guard<std::mutex> lock(g_stub_mutex);
	for (int idx = 0; idx < (int)g_servers.size(); idx++) {
		if (g_servers[idx].server_id == server_id) {
			return AttemptConnectLocked(idx, stub);
		}
	}
	return false;
}

void UpdateCurrentServerId(const DocumentContent& doc_content) {
	int id = doc_content.GetServerId();
	if (id < 0) return;
	int idx = g_current_server_idx.load();
	if (idx >= 0 && idx < (int)g_servers.size()) {
		g_servers[idx].server_id = id;
	}
}

// Handle invalid document by trying to connect to the primary server
bool HandleInvalidDocument(const DocumentContent& doc_content, ClientStub& stub) {
	UpdateCurrentServerId(doc_content);
	int hint = doc_content.GetPrimaryHint();
	if (ConnectToServerId(hint, stub)) {
		return true;
	}
	return TryNextServer(stub);
}

DocumentContent ExecuteDocRequest(ClientStub& stub, int client_id, int opcode, int position, char character) {
	DocumentRequest request;
	request.SetRequest(client_id, opcode, position, character);
	g_stub_mutex.lock();
	DocumentContent response = stub.SendDocumentRequest(request);
	g_stub_mutex.unlock();
	UpdateCurrentServerId(response);
	return response;
}

// Background thread that polls server for updates every 2 seconds
void BackgroundRefreshThread(ClientStub* stub) {
	while (g_running) {
		std::this_thread::sleep_for(std::chrono::seconds(2));
		
		if (!g_running) break;
		
        // refresh immediately if needs redisplay flag is true
		if (g_needs_redisplay.exchange(false)) {
			if (!g_display_locked.load()) {
				std::string doc_copy;
				int cursor_copy = 0;
				SyncLocalDocument(doc_copy, cursor_copy);
				RenderDocument(doc_copy, cursor_copy, g_client_id);
			}
			continue;
		}
		
		// Check if user was recently active (within last 3 seconds)
		long current_time = std::time(nullptr);
		long last_activity = g_last_user_activity;
		long seconds_since_activity = current_time - last_activity;
		
		// Only update if user is idle (hasn't typed in 3+ seconds)
		if (seconds_since_activity < 3) {
			continue;
		}
		
		// Check if main thread is displaying
		if (g_display_locked) {
			continue;
		}
		
		// Try to lock - if can't lock, skip this cycle (main thread is using stub)
        if (!g_stub_mutex.try_lock()) {
            continue;
        }
		
		// Poll server for latest document
		DocumentContent doc_content = stub->ReadDocument(g_client_id);
		g_stub_mutex.unlock();  // Release lock after operation
		UpdateCurrentServerId(doc_content);
		
        if (!doc_content.IsValid()) {
            if (HandleInvalidDocument(doc_content, *stub)) {
                if (g_stub_mutex.try_lock()) {
                    doc_content = stub->ReadDocument(g_client_id);
                    g_stub_mutex.unlock();
					UpdateCurrentServerId(doc_content);
                    
                    if (!doc_content.IsValid()) {
                        continue;
                    }
                } else {
                    continue;  // Main thread is using stub
                }
            } else {
                continue;  // All servers down, try again next cycle
            }
        }
		
		std::string new_document = doc_content.GetContentString();
		
		// Check if document changed
		g_doc_mutex.lock();
		if (new_document != g_document) {
			g_document = new_document;
			
			// Adjust cursor ONLY if it's now out of bounds
			int cursor = g_cursor_pos;
			if (cursor > (int)g_document.length()) {
				g_cursor_pos = g_document.length();
				cursor = g_cursor_pos;
			}
			
			// Redisplay - safe now because user is idle
			RenderDocument(g_document, cursor, g_client_id);
		}
		g_doc_mutex.unlock();
	}
}

int main(int argc, char *argv[]) {
	std::string initial_ip;
	int initial_port;
	int client_id;
	
	if (argc < 3) {
		std::cout << "Usage: " << argv[0] << " [server_ip] [port] [client_id]" << std::endl;
		std::cout << "Example: " << argv[0] << " 127.0.0.1 12345 1" << std::endl;
		std::cout << "  Connect to any one server" << std::endl;
		std::cout << "  Automatic failover if server fails." << std::endl;
		return 0;
	}
	
	initial_ip = argv[1];
	initial_port = atoi(argv[2]);
	client_id = atoi(argv[3]);
	
	// Connect to initial server and receive server list
	ClientStub stub;
	ServerListResponse server_list;
	
	std::cout << "Connecting to " << initial_ip << ":" << initial_port << "..." << std::endl;
	if (!stub.Init(initial_ip, initial_port, server_list)) {
		std::cerr << "Failed to connect to server!" << std::endl;
		return 1;
	}
	
	std::cout << "Connected! Discovered servers:" << std::endl;
	
	// Add the current server first (the one we're connected to)
	ServerEndpoint initial_endpoint;
	initial_endpoint.ip = initial_ip;
	initial_endpoint.port = initial_port;
	initial_endpoint.server_id = -1;
	g_servers.push_back(initial_endpoint);
	g_current_server_idx = 0;
	std::cout << "  [Current] " << initial_ip << ":" << initial_port << std::endl;
	
	// Add peers from server list for failover
	for (int i = 0; i < server_list.GetNumServers(); i++) {
		ServerInfo info = server_list.GetServer(i);
		// Skip if it's the same as initial server, dont add twice
		if (std::string(info.ip) == initial_ip && info.port == initial_port) {
			continue;
		}
		ServerEndpoint endpoint;
		endpoint.ip = std::string(info.ip);
		endpoint.port = info.port;
		endpoint.server_id = info.server_id;
		g_servers.push_back(endpoint);
		std::cout << "  [Backup]  " << info.ip << ":" << info.port << std::endl;
	}
	
	std::cout << "Automatic failover enabled with " << (g_servers.size() - 1) << " backup server(s)" << std::endl;
	
	sleep(1);
	
	// Read initial document
	DocumentContent doc_content = stub.ReadDocument(client_id);
	UpdateCurrentServerId(doc_content);
	if (!doc_content.IsValid()) {
		//std::cerr << "Initial document fetch failed. Attempting failover..." << std::endl;
		if (TryNextServer(stub)) {
			doc_content = stub.ReadDocument(client_id);
			UpdateCurrentServerId(doc_content);
		} else {
			g_all_servers_down = true;
		}
	}
	
	std::string document;
	if (doc_content.IsValid()) {
		document = doc_content.GetContentString();
		g_all_servers_down = false;
	} else {
		document = "";
		g_all_servers_down = true;
	}
	int cursor_pos = document.length();  // Start cursor at end
	
	auto handle_all_servers_down = [&]() {
		SyncLocalDocument(document, cursor_pos);
		RenderDocument(document, cursor_pos, client_id);
	};
	
	// Initialize global state for background thread
	g_client_id = client_id;
	g_document = document;
	g_cursor_pos = cursor_pos;
	g_running = true;
	g_last_user_activity = std::time(nullptr);
	
	// Start background refresh thread
	std::thread refresh_thread(BackgroundRefreshThread, &stub);
	
	// Enable raw mode for character-by-character input
	EnableRawMode();
	
	// Display initial document
	DisplayDocument(document, cursor_pos, client_id);
	
	// Main editing loop
	char c;
	bool running = true;
	
	while (running && read(STDIN_FILENO, &c, 1) == 1) {
		// Update user activity timestamp on any keystroke
		g_last_user_activity = std::time(nullptr);
		
		bool refresh_needed = false;
		
		if (c == 18) {  // Ctrl+R (ASCII 18) - Manual refresh from server
			g_stub_mutex.lock();
			doc_content = stub.ReadDocument(client_id);
			g_stub_mutex.unlock();
			UpdateCurrentServerId(doc_content);
			
			if (!doc_content.IsValid()) {
				if (HandleInvalidDocument(doc_content, stub)) {
					g_stub_mutex.lock();
					doc_content = stub.ReadDocument(client_id);
					g_stub_mutex.unlock();
					UpdateCurrentServerId(doc_content);
				} else {
					handle_all_servers_down();
					continue;
				}
			}
			if (doc_content.IsValid()) {
				g_doc_mutex.lock();
				document = doc_content.GetContentString();
				g_document = document;
				if (cursor_pos > (int)document.length()) {
					cursor_pos = document.length();
				}
				g_cursor_pos = cursor_pos;
				g_doc_mutex.unlock();
				refresh_needed = true;
			}
		}
		else if (c == 1) {  // Ctrl+A - Move to start
			cursor_pos = 0;
			g_doc_mutex.lock();
			g_cursor_pos = cursor_pos;
			document = g_document;  // Get current doc for display
			g_doc_mutex.unlock();
			refresh_needed = true;
		}
		else if (c == 5) {  // Ctrl+E - Move to end
			g_doc_mutex.lock();
			document = g_document;
			g_doc_mutex.unlock();
			cursor_pos = document.length();
			g_doc_mutex.lock();
			g_cursor_pos = cursor_pos;
			g_doc_mutex.unlock();
			refresh_needed = true;
		}
		else if (c == 6) {  // Ctrl+F - Move forward
			g_doc_mutex.lock();
			document = g_document;
			g_doc_mutex.unlock();
			if (cursor_pos < (int)document.length()) {
				cursor_pos++;
				g_doc_mutex.lock();
				g_cursor_pos = cursor_pos;
				g_doc_mutex.unlock();
				refresh_needed = true;
			}
		}
		else if (c == 2) {  // Ctrl+B - Move backward
			if (cursor_pos > 0) {
				cursor_pos--;
				g_doc_mutex.lock();
				g_cursor_pos = cursor_pos;
				document = g_document;  // Get current doc for display
				g_doc_mutex.unlock();
				refresh_needed = true;
			}
		}
		else if (c == 127 || c == 8) {  // Backspace or Delete
            if (cursor_pos > 0) {
                // Delete character before cursor
                g_last_user_activity = std::time(nullptr);
                
                DocumentContent op_response = ExecuteDocRequest(stub, client_id, DOC_OP_DELETE, cursor_pos - 1, '\0');
                bool success = op_response.IsValid();
                
                if (!success) {
                    if (HandleInvalidDocument(op_response, stub)) {
                        op_response = ExecuteDocRequest(stub, client_id, DOC_OP_DELETE, cursor_pos - 1, '\0');
                        success = op_response.IsValid();
                    } else {
                        handle_all_servers_down();
                        continue;
                    }
                }
				
				if (success) {
					// Update document immediately from server
					g_stub_mutex.lock();
					doc_content = stub.ReadDocument(client_id);
					g_stub_mutex.unlock();
					UpdateCurrentServerId(doc_content);
					
					if (doc_content.IsValid()) {
						document = doc_content.GetContentString();
						cursor_pos--;
						
						// Update shared state for background thread
						g_doc_mutex.lock();
						g_document = document;
						g_cursor_pos = cursor_pos;
						g_doc_mutex.unlock();
						
						// Display immediately - don't wait for background refresh
						refresh_needed = true;
					} else {
						if (HandleInvalidDocument(doc_content, stub)) {
							g_stub_mutex.lock();
							doc_content = stub.ReadDocument(client_id);
							g_stub_mutex.unlock();
							UpdateCurrentServerId(doc_content);
							if (!doc_content.IsValid()) {
								handle_all_servers_down();
								continue;
							}
							document = doc_content.GetContentString();
							cursor_pos--;
							g_doc_mutex.lock();
							g_document = document;
							g_cursor_pos = cursor_pos;
							g_doc_mutex.unlock();
							refresh_needed = true;
						} else {
							handle_all_servers_down();
							continue;
						}
					}
				}
			}
		}
		else if (c >= 32 && c < 127) {  // Printable characters
			// Insert character at cursor position
            g_last_user_activity = std::time(nullptr);
            
            DocumentContent op_response = ExecuteDocRequest(stub, client_id, DOC_OP_INSERT, cursor_pos, c);
            bool success = op_response.IsValid();
            
            if (!success) {
                if (HandleInvalidDocument(op_response, stub)) {
                    op_response = ExecuteDocRequest(stub, client_id, DOC_OP_INSERT, cursor_pos, c);
                    success = op_response.IsValid();
                } else {
                    handle_all_servers_down();
                    continue;
                }
            }
			
			if (success) {
				// Update document immediately from server
				g_stub_mutex.lock();
				doc_content = stub.ReadDocument(client_id);
				g_stub_mutex.unlock();
				UpdateCurrentServerId(doc_content);
				
				if (doc_content.IsValid()) {
					document = doc_content.GetContentString();
					cursor_pos++;
					
					// Update shared state for background thread
					g_doc_mutex.lock();
					g_document = document;
					g_cursor_pos = cursor_pos;
					g_doc_mutex.unlock();
					
					// Force immediate display
					refresh_needed = true;
				} else {
					if (HandleInvalidDocument(doc_content, stub)) {
						g_stub_mutex.lock();
						doc_content = stub.ReadDocument(client_id);
						g_stub_mutex.unlock();
						UpdateCurrentServerId(doc_content);
						if (!doc_content.IsValid()) {
							handle_all_servers_down();
							continue;
						}
						document = doc_content.GetContentString();
						cursor_pos++;
						g_doc_mutex.lock();
						g_document = document;
						g_cursor_pos = cursor_pos;
						g_doc_mutex.unlock();
						refresh_needed = true;
					} else {
						handle_all_servers_down();
						continue;
					}
				}
			}
		}
		else if (c == 10 || c == 13) {  // Enter key - insert newline
			DocumentContent op_response = ExecuteDocRequest(stub, client_id, DOC_OP_INSERT, cursor_pos, '\n');
			bool success = op_response.IsValid();
			
			if (!success) {
				if (HandleInvalidDocument(op_response, stub)) {
					op_response = ExecuteDocRequest(stub, client_id, DOC_OP_INSERT, cursor_pos, '\n');
					success = op_response.IsValid();
				} else {
					handle_all_servers_down();
					continue;
				}
			}
			
			if (success) {
				g_stub_mutex.lock();
				doc_content = stub.ReadDocument(client_id);
				g_stub_mutex.unlock();
				UpdateCurrentServerId(doc_content);
				
				if (doc_content.IsValid()) {
					document = doc_content.GetContentString();
					cursor_pos++;
					g_doc_mutex.lock();
					g_document = document;
					g_cursor_pos = cursor_pos;
					g_doc_mutex.unlock();
					refresh_needed = true;
				} else {
					if (HandleInvalidDocument(doc_content, stub)) {
						g_stub_mutex.lock();
						doc_content = stub.ReadDocument(client_id);
						g_stub_mutex.unlock();
						UpdateCurrentServerId(doc_content);
						if (!doc_content.IsValid()) {
							handle_all_servers_down();
							continue;
						}
						document = doc_content.GetContentString();
						cursor_pos++;
						g_doc_mutex.lock();
						g_document = document;
						g_cursor_pos = cursor_pos;
						g_doc_mutex.unlock();
						refresh_needed = true;
					} else {
						handle_all_servers_down();
						continue;
					}
				}
			}
		}
		
		if (refresh_needed) {
			RenderDocument(document, cursor_pos, client_id);
		}
	}
	
	// Cleanup - stop background thread
	g_running = false;
	refresh_thread.join();
	
	// Restore normal screen and terminal mode
	DisableRawMode();
	
	return 0;
}

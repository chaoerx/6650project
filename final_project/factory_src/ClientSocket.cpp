#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <net/if.h>
#include <netdb.h>
#include <netinet/tcp.h>
#include <sys/types.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/select.h>

#include "ClientSocket.h"

int ClientSocket::Init(std::string ip, int port) {
	// Clean up any existing connection first
	if (is_initialized_ || fd_ >= 0) {
		Close();
	}
	
	// Ensure clean state
	fd_ = -1;
	is_initialized_ = false;
	
	struct sockaddr_in addr;
	fd_ = socket(AF_INET, SOCK_STREAM, 0);
	
	if (fd_ < 0) {
		return 0;
	}

	memset(&addr, '\0', sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = inet_addr(ip.c_str());
	addr.sin_port = htons(port);
	
	// Make socket non-blocking for connect with timeout
	int flags = fcntl(fd_, F_GETFL, 0);
	if (flags == -1) {
		close(fd_);
		return 0;
	}
	fcntl(fd_, F_SETFL, flags | O_NONBLOCK);
	
	int result = connect(fd_, (struct sockaddr *) &addr, sizeof(addr));
	// return immediately if connection fails 
	if (result < 0 && errno != EINPROGRESS) {
		close(fd_);
		fd_ = -1;
		return 0;
	}
	
	// Wait 2sec if connection is in progress to complete
	if (result < 0) {
		fd_set fdset;
		FD_ZERO(&fdset);
		FD_SET(fd_, &fdset);
		
		struct timeval tv;
		tv.tv_sec = 2;
		tv.tv_usec = 0;
		
		// return if connection still not successful after 2sec
		result = select(fd_ + 1, NULL, &fdset, NULL, &tv);
		if (result <= 0) {
			close(fd_);
			fd_ = -1;
			return 0;
		}
		
		// still return early if there is an error
		int error = 0;
		socklen_t len = sizeof(error);
		if (getsockopt(fd_, SOL_SOCKET, SO_ERROR, &error, &len) < 0 || error != 0) {
			close(fd_);
			fd_ = -1;
			return 0;
		}
	}
	
	// Restore blocking mode
	fcntl(fd_, F_SETFL, flags);
	
	// Set send/recv timeouts so operations don't hang on dead peers
	struct timeval timeout;
	timeout.tv_sec = 1;
	timeout.tv_usec = 0;
	setsockopt(fd_, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
	setsockopt(fd_, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));
	
	is_initialized_ = true;
	return 1;
}


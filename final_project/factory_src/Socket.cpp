#include "Socket.h"

#include <iostream>

#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include <arpa/inet.h>
#include <net/if.h>
#include <netdb.h>
#include <netinet/tcp.h>
#include <sys/ioctl.h>
#include <sys/types.h>

Socket::Socket() : is_initialized_(false), nagle_(NAGLE_ON) {
	fd_ = -1;  // Initialize to -1 (invalid socket)
}

Socket::~Socket() {
	if (is_initialized_) {
		Close();
	}
}


int Socket::Send(char *buffer, int size, int flags) {
	// Check if socket is valid before attempting to send
	if (fd_ < 0 || !is_initialized_) {
		return 0;
	}
	
	int bytes_written = 0;
	int offset = 0;
	while (size > 0) {
		bytes_written = send(fd_, buffer + offset, size, flags);
		if (bytes_written < 0) {
			/*
			if (errno == EAGAIN || errno == EWOULDBLOCK) {
				perror("ERROR: send retry");
				continue;
			}
			*/
			// Connection lost - close socket and return failure
			// Failover logic in client will handle reconnection
			Close();
			return 0;
		}
		size -= bytes_written;
		offset += bytes_written;
		assert(size >= 0);
	}
	return 1;
}

int Socket::Recv(char *buffer, int size, int flags) {
	// Check if socket is valid before attempting to receive
	if (fd_ < 0 || !is_initialized_) {
		return 0;
	}
	
	int bytes_read = 0;
	int offset = 0;
	while (size > 0) {
		bytes_read = recv(fd_, buffer + offset, size, flags);
		if (bytes_read <= 0) {
			/*
			if (errno == EAGAIN || errno == EWOULDBLOCK) {
				//perror("ERROR: recv retry");
				continue;
			}
			*/
			//perror("ERROR: failed to recv");
			Close();
			return 0;
		}
		assert(bytes_read != 0);

		size -= bytes_read;
		offset += bytes_read;
		assert(size >= 0);
	}
	return 1;
}

int Socket::NagleOn(bool on_off) {
	nagle_ = (on_off ? NAGLE_ON : NAGLE_OFF);
	int result = setsockopt(fd_, IPPROTO_TCP, TCP_NODELAY,
				(void *) &nagle_, sizeof(int));
	if (result < 0) {
		perror("ERROR: setsockopt failed");
		return 0;
	}
	return 1;
}

bool Socket::IsNagleOn() {
	return (nagle_ == NAGLE_ON) ? true : false;
}

void Socket::Close() {
	if (fd_ >= 0) {
		shutdown(fd_, SHUT_RDWR);
		close(fd_);
		usleep(100000);  // 100ms delay to allow graceful shutdown
	}
	fd_ = -1;
	is_initialized_ = false;
}







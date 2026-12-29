#pragma once
// What Windows and all others call differently about sockets. Everything else in this folder is the same on every computer.
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#endif

namespace platforms::sockets {

#ifdef _WIN32
using Socket = SOCKET;
using Size = int;
constexpr Socket no_socket = INVALID_SOCKET;
#else
using Socket = int;
using Size = std::size_t;
constexpr Socket no_socket = -1;
#endif
#ifdef MSG_NOSIGNAL
constexpr int send_flags = MSG_NOSIGNAL;
#else
constexpr int send_flags = 0;
#endif

// Windows wants to know beforehand that a program uses its network, and when it does not any more
class SocketsInUse {
public:
    SocketsInUse();
    ~SocketsInUse();
    SocketsInUse(const SocketsInUse&) = delete;
    SocketsInUse& operator=(const SocketsInUse&) = delete;
};

void close_socket(Socket socket);
// From now on nothing waits
bool never_wait(Socket socket);
// Of a connection: when the other side closes it, the program must not be ended for that
void never_signal(Socket socket);
// After a call that has failed: nothing more is there
bool nothing_there();
bool port_is_taken();

// Through which this computer reaches the internet; nothing: there is none, or the system does not say it
std::optional<in_addr> router_address();

// Where everybody in the same network hears something, one for each network that this computer is in
std::vector<in_addr> addresses_for_all();

}  // namespace platforms::sockets

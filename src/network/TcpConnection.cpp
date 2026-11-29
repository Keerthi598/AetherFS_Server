#include "TcpConnection.hpp"

TcpConnection::TcpConnection(TcpConnection &&other) noexcept 
    : socket_(std::move(other.socket_)),
    peer_(std::move(other.peer_)){

}

TcpConnection& TcpConnection::operator=(TcpConnection &&other) noexcept {
    // TODO: insert return statement here
    socket_ = std::move(other.socket_);
    peer_ = std::move(other.peer_);

    return *this;
}

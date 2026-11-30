#include "ClientSessionHandler.hpp"

ClientSessionHandler::ClientSessionHandler()
    : tcpConn_(TcpSocket::adopt(0), sockaddr_in{}) {
}

ClientSessionHandler::~ClientSessionHandler() {
    tcpConn_.closeConnection();
}

void ClientSessionHandler::newConnection(TcpConnection &&tcpConn) {
    tcpConn_ = std::move(tcpConn);
}

void ClientSessionHandler::process() {
    
}

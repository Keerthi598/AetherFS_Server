#include "NetworkServer.hpp"
#include "DiscWriteHandler.hpp"
#include <sys/eventfd.h>
#include <poll.h>
#include <iostream>
#include <thread>

NetworkServer::NetworkServer(uint16_t port, BufferPool* bufferpool, DiscPool* discPool)
    : listener_(port),
      stop_server_fd_(RegSocket::adopt(eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC))),
      worker_pool_(16, bufferpool, discPool) {
    std::cout << "[SERVER] Port: " << port << "\n";
}

void NetworkServer::start() {
    std::cout << "[SERVER] Starting the server...\n";

    DiscWriteHandler &handler = DiscWriteHandler::getInstance();
    std::thread process_disc_writes(&DiscWriteHandler::processCompletions, &handler);

    pollfd fds[2]{};
    fds[0].fd = listener_.get_underlying_fd();
    fds[0].events = POLLIN;

    fds[1].fd = stop_server_fd_.get();
    fds[1].events = POLLIN;
    
    std::cout << "[SERVER] The server has been started successfully (^.^)\n";
    std::thread stop_listener(&NetworkServer::stop, this);

    // int zeros = 0;

    while (true) {
        fds[0].revents = 0;
        fds[1].revents = 0;

        int ready = poll(fds, 2, -1);
        if (ready < 0) {
            if (errno == EINTR) {
                continue;
            }
            std::perror("poll");
            break;
        }

        if (fds[0].revents & POLLIN) {
            // A Tcp connection is being requested by a client
            
            // I get a TcpConnection
            TcpConnection conn{std::move(listener_.accept_req())};
            // if (conn.getSocket() == 0)
            //     ++zeros;
            // Give TcpConnection object to the worker threads via enqueue
            worker_pool_.enqueue(std::move(conn));
        }

        if (fds[1].revents & POLLIN) {
            uint64_t stop_signal = 0;
            ssize_t n = read(stop_server_fd_.get(), &stop_signal, sizeof(stop_signal));
            break;
        }
    }

    // std::cout << "Zeros: " << zeros << "\n";
    std::cout << "[SERVER] A request to stop the server has been initiated.\n";
    std::cout << "[SERVER] All incoming requests have been stopped.\n";
    listener_.close();
    stop_listener.join();
    process_disc_writes.join();
}

void NetworkServer::stop() {
    std::cout << "[SERVER] Type Stop and press enter to stop the server\n";
    std::string stop_server_command;
    std::cin >> stop_server_command;

    uint64_t signal_val = 1;
    ssize_t n = write(stop_server_fd_.get(), &signal_val, sizeof(signal_val));

    DiscWriteHandler::getInstance().requestStop();
}

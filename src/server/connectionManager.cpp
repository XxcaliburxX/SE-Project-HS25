#include "server/connectionManager.h"
#include "server/connectionInfo.h"
#include <poll.h>
#include <sys/poll.h>
#include <sockpp/tcp_socket.h>
#include <sockpp/socket.h>
#include <thread>


ConnectionManager::ConnectionManager(sockpp::inet_address address): address(address) {
    acceptor = sockpp::tcp_acceptor(address);
    if (!acceptor) throw std::runtime_error("Error creating acceptor: " + acceptor.last_error_str());
    acceptor.set_non_blocking(true);

    //create thread that runs in acceptor
    std::thread([this]() {
        while (true) {
            std::cout << "ConnectionManager: waiting for events..." << std::endl;
            this->waitForEvent();
            this->check_new_connections();
            this->check_incoming_messages();
        }
    }).detach();
}

ConnectionManager::~ConnectionManager() {
    acceptor.close();
}

void ConnectionManager::check_new_connections(){
    if(acceptor) {
        sockpp::tcp_socket newSock = acceptor.accept();
        newSock.set_non_blocking(true);
        if (newSock) {
            ConnectionInfo newConn;
            newConn.clientSocket = std::move(newSock);
            newConn.playerId = static_cast<int>(42);
            connections.push_back(std::move(newConn));
            std::cout << "New connection accepted" << std::endl;
        }
    }
}

void ConnectionManager::check_incoming_messages(){
    for(auto& conn : connections) {
        char buf[1024];//TODO is this enough?
        ssize_t nbytes = conn.clientSocket.read(buf, sizeof(buf));

        if(nbytes == EWOULDBLOCK || nbytes == EAGAIN) {//check both for portability reasons.. should be the same
            continue;
        }else if (nbytes <= 0) {
            //TODO handle disconnect
            std::cout << "Player " << conn.playerId << " disconnected\n";
        }else{
            //TODO handle message
            std::cout << "Received " << nbytes << " bytes from " << conn.playerId << "\n";
        }
    }
}

/*
This method waits for events on all connections using the poll system call. (The thread will not consume unneccessary CPU while waiting.)
*/
void ConnectionManager::waitForEvent() {
    std::vector<pollfd> fds;

    //socket that listens for new connections
    fds.push_back(pollfd{acceptor.handle(), POLLIN, 0});

    //push all connections into the fds vector
    for(const auto& conn : connections) {
        fds.push_back(pollfd{conn.clientSocket.handle(), POLLIN, 0});
    }

    int n = poll(fds.data(), fds.size(), -1); // actual block call

    if (n < 0) {//This shouldn't happen
        perror("poll");
        return;
    }
}
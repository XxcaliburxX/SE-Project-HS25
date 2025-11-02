#include "server/connectionManager.h"
#include "server/connectionInfo.h"
#include <poll.h>
#include <sys/poll.h>
#include <sockpp/tcp_socket.h>
#include <sockpp/socket.h>
#include <thread>
#include <errno.h>



ConnectionManager::ConnectionManager(sockpp::inet_address address, MessageHandler& messageHandler): address(address), messageHandler(messageHandler) {
    pipe(pipefd);
    acceptor = sockpp::tcp_acceptor(address);
    if (!acceptor) throw std::runtime_error("Error creating acceptor: " + acceptor.last_error_str());
    acceptor.set_non_blocking(true);

    // acceptor socket
    fds.push_back({acceptor.handle(), POLLIN, 0});

    // internal pipe for wakeup.. use pipefd[0] since it's read end
    fds.push_back({pipefd[0], POLLIN, 0});

    //create thread that runs in acceptor
    worker = std::thread([this]() {
        while(!stopThread){
            if(stopThread) break;
            std::cout << "ConnectionManager: waiting for events... (" << connections.size() << ")" << std::endl;
            this->waitForEvents();
            this->handleEvents();
        }
    });
}

ConnectionManager::~ConnectionManager() {
    stopThread = true;
    write(pipefd[1], "x", 1); // wake up poll
    worker.join();
    acceptor.close();
}

void ConnectionManager::check_new_connections(){
    sockpp::tcp_socket newSock = acceptor.accept();
    if (newSock) {
        newSock.set_non_blocking(true);
        ConnectionInfo newConn;
        newConn.clientSocket = std::move(newSock);
        newConn.playerId = nextPlayerId++;
        // add to poll fds
        connections.push_back(std::move(newConn));
        // add to connections
        fds.push_back(pollfd{connections.back().clientSocket.handle(), POLLIN, 0});

        std::cout << "New connection accepted" << std::endl;
    }
}

bool ConnectionManager::check_incoming_messages(int i) {
    ConnectionInfo& conn = connections[i];
    char buf[1024];
    ssize_t nbytes;

    while ((nbytes = conn.clientSocket.read(buf, sizeof(buf))) > 0) {
        conn.messageBuffer.append(buf, nbytes);
        if (nbytes < sizeof(buf)) break;
    }

    if (nbytes == 0) { // client disconnected
        std::cout << "Player " << conn.playerId << " disconnected" << std::endl;
        return false;
    } else if (nbytes < 0) {
        if (errno == EWOULDBLOCK || errno == EAGAIN){ // no data for now
            std::cout << "Probably shouldn't happen (no data gotten but errno = EWOULDBLOCK or EAGAIN)" << std::endl;
            return true;
        }
        perror("read error");
        return false;
    }

    if (!conn.messageBuffer.empty()) {
        std::cout << "Received message from player " << conn.playerId << ": " << conn.messageBuffer << " (needs handling)" << std::endl;
        //TODO
    }

    return true;
}

/*
This method waits for events on all connections using the poll system call. (The thread will not consume unneccessary CPU while waiting.)
*/

void ConnectionManager::waitForEvents() {

    int n = poll(fds.data(), fds.size(), -1);
    if (n < 0) { perror("poll"); return; }
}

void ConnectionManager::handleEvents() {
    // Check acceptor first
    if (fds[0].revents & POLLIN)
        check_new_connections();
    
    // Check clients
    std::vector<size_t> disconnectedIndices;
    for (size_t i = 0; i < connections.size(); ++i) {
        if (fds[i + 2].revents & POLLIN) { // +2 because acceptor and pipe are first
            if (!check_incoming_messages(i))
                disconnectedIndices.push_back(i);
        }
    }
    
    // Remove disconnected clients
    for (auto it = disconnectedIndices.rbegin(); it != disconnectedIndices.rend(); ++it) {
        size_t idx = *it;
        std::cout << "Removing player " << connections[idx].playerId << std::endl;
        connections[idx] = std::move(connections.back());
        connections.pop_back();
    
        fds[idx + 2] = fds.back();
        fds.pop_back();
    }
}
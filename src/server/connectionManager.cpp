#include "server/connectionManager.h"
#include "server/connectionInfo.h"
#include <mutex>
#include <poll.h>
#include <string>
#include <sys/poll.h>
#include <sockpp/tcp_socket.h>
#include <sockpp/socket.h>
#include <thread>
#include <errno.h>



//constructor. Will start up the acceptor and worker thread
ConnectionManager::ConnectionManager(sockpp::inet_address address, long reconnectTimeoutMs, MessageHandler& messageHandler, ReconnectManager& reconnectManager): address(address), reconnectTimeoutMs(reconnectTimeoutMs), messageHandler(messageHandler), reconnectManager(reconnectManager) {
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
            std::cout << "ConnectionManager: waiting for events... (" << connections.size() << ")" << std::endl;
            this->waitForEvents();
            this->handleEvents();
        }
    });
}

//destructor. Will stop thread and close acceptor
ConnectionManager::~ConnectionManager() {
    stopThread = true;
    write(pipefd[1], "x", 1); // wake up poll
    worker.join();
    acceptor.close();
    close(pipefd[0]);
    close(pipefd[1]);
}

//check for new connections and adds them to the list
void ConnectionManager::check_new_connections(){
    sockpp::tcp_socket newSock = acceptor.accept();
    if (newSock) {
        newSock.set_non_blocking(true);
        ConnectionInfo newConn;
        newConn.clientSocket = std::move(newSock);
        newConn.playerId = nextPlayerId++;

        std::unique_lock lock(connectionsMutex);
        // add to poll fds
        connections.push_back(std::move(newConn));
        // add to connections
        fds.push_back(pollfd{connections.back().clientSocket.handle(), POLLIN, 0});
        
        std::cout << "New connection accepted, assigned player: " << connections.back().playerId << std::endl;
    }
}

//checks if client i has incoming messages.
//TODO : and prints them to the console for now.
//return false if disconnected
bool ConnectionManager::check_incoming_messages(int i) {
    std::shared_lock lock(connectionsMutex);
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
        // When there's a new line the massage is complete
        size_t pos;
        while ((pos = conn.messageBuffer.find('\n')) != std::string::npos) {
            std::string line = conn.messageBuffer.substr(0, pos);
            conn.messageBuffer.erase(0, pos + 1);
            nlohmann::json j = nlohmann::json::parse(line, nullptr, false);
            if (j.is_discarded()) {
                std::cerr << "Invalid JSON received from player " << conn.playerId << ": " << line << std::endl;
            }else{
                Message msg = j;
                msg.sender = conn.playerId;
                messageHandler.addMessage(msg);
            }
        }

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

    // clear internal pipe (which is only used to wake the thread up).
    if (fds[1].revents & POLLIN) {
        char tmp[16];
        read(pipefd[0], tmp, sizeof(tmp));
    }
}

/*
When the thread is woken up by poll, this method checks which events occured and handles them.
*/
void ConnectionManager::handleEvents() {
    // Check acceptor first
    if (fds[0].revents & POLLIN)
        check_new_connections();
    
    // Check clients
    std::vector<size_t> disconnectedIndices;
    std::vector<int> disconnectedPlayerIds;

    {
        std::shared_lock lock(connectionsMutex);
        for (size_t i = 0; i < connections.size(); ++i) {
            if (fds[i + 2].revents & POLLIN) { // +2 because acceptor and pipe are first
                int pid = connections[i].playerId;
                if (!check_incoming_messages(i)) {
                    disconnectedIndices.push_back(i);
                    disconnectedPlayerIds.push_back(pid);
                }
            }

            if (connections[i].needsWrite) {
                flush_outgoing(i);
            }
        }
    }

    {
        std::unique_lock unique_lock(connectionsMutex);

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
    
    for (int pid : disconnectedPlayerIds) {
        messageHandler.notifyDisconnect(pid);
    }
}

//sends message to client by playerId
bool ConnectionManager::send_to_client(int playerId, const Message& msg) {
    std::shared_lock lock(connectionsMutex);
    bool found = false;
    for (size_t i = 0; i < connections.size(); ++i) {
        auto& conn = connections[i];
        if (conn.playerId == playerId) {
            std::lock_guard<std::mutex> lockO(conn.outgoingMutex);
            nlohmann::json j = msg;
            conn.outgoingQueue.push_back(j.dump() + "\n");
            conn.needsWrite = true;
            write(pipefd[1], "x", 1); // wake up poll
            found = true;
            break;
        }
    }
    if (!found) {
        std::cerr << "ConnectionManager: playerId " << playerId << " not found, cannot send message." << std::endl;
        return false;
    }else{
        nlohmann::json j = msg;
        std::cout << "ConnectionManager: playerId " << playerId << " found, message (" << j.dump() << ") queued." << std::endl;
        return true;
    }
}

//actually sends the messasge to client i
//manages the wakeup from poll aswell.
void ConnectionManager::flush_outgoing(size_t i) {
    std::shared_lock shared_lock(connectionsMutex);
    ConnectionInfo& conn = connections[i];
    pollfd& pfd = fds[i + 2];

    std::lock_guard<std::mutex> lock(conn.outgoingMutex);

    while (!conn.outgoingQueue.empty()) {
        std::string& msg = conn.outgoingQueue.front();
        ssize_t n = conn.clientSocket.write(msg.data(), msg.size());

        if (n < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                pfd.events |= POLLOUT; // try later
                break;
            } else {
                std::cerr << "Write error on player " << conn.playerId << "\n";
                conn.outgoingQueue.clear();
                break;
            }
        } else if ((size_t)n < msg.size()) {
            std::cout << "ConnectionManager: message sent to player " << conn.playerId << ": " << msg.substr(0, n) << std::endl;
            msg.erase(0, n);
            pfd.events |= POLLOUT;
            break;
        } else {
            std::cout << "ConnectionManager: message sent to player " << conn.playerId << ": " << msg << std::endl;
            conn.outgoingQueue.pop_front();
        }
    }

    if (conn.outgoingQueue.empty()) {
        pfd.events &= ~POLLOUT;
        conn.needsWrite = false;
    }
}
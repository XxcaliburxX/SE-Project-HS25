#include <iostream>
#include "messageHandler.h"
#include "uiController.h"

MessageHandler::MessageHandler(UiController* uiC) : uiController(uiC) {}

void MessageHandler::addMessage(const Message& msg) {
    std::lock_guard<std::mutex> lock(queueMutex);
    queue.push(msg);
}

void MessageHandler::handleMessages() {
    std::queue<Message> localQ;

    {
        std::lock_guard<std::mutex> lock(queueMutex);
        std::swap(localQ, queue);
    }

    while (!localQ.empty()) {
        Message msg = localQ.front();

        if (!uiController) {
            localQ.pop();
            continue;
        }

        // TODO: add all message handling here
        // Check emptiness, if okay move on to switch-case handling of messages
        try {
            if (msg.type.empty()) {
                std::cerr << "Message Handling aborted. A type is missing in the message " << j_msg.dump() << std::endl;
                std::abort();
            }

            switch (msg.type) {
            case (msg.type == "hostLobbyRequest"):
                break;
            case (msg.type == "hostLobbyDetails"):
                break;
            case (msg.type == "getLobbiesRequest"):
                break;
            case (msg.type == "lobbiesDetails"):
                break;
            case (msg.type == "joinLobbyRequest"):
                break;
            case (msg.type == "joinLobbyDetails"):
                break;
            case (msg.type == "heartbeat"):
                break;
            case (msg.type == "readyStatus"):
                break;
            case (msg.type == "broadcastReadyStatus"):
                break;
            case (msg.type == "notifyReadyUp"):
                break;
            case (msg.type == "broadcastReadyUp"):
                break;
            case (msg.type == "updateSettings"):
                break;
            case (msg.type == "broadcastSettings"):
                break;
            case (msg.type == "removePlayer"):
                break;
            case (msg.type == "gotKick"):
                break;
            case (msg.type == "sendLeaveLobby"):
                break;
            case (msg.type == "getLeaderboard"):
                break;
            case (msg.type == "broadcastLeaderboard"):
                break;
            case (msg.type == "getPlayersRequest"):
                break;
            case (msg.type == "broadcastPlayers"):
                break;
            case (msg.type == "gameStart"):
                break;
            case (msg.type == "broadcastGameStart"):
                break;
            case (msg.type == "getGameState"):
                break;
            case (msg.type == "broadcastGameState"):
                break;
            case (msg.type == "broadcastPrivateState"):
                break;
            case (msg.type == "sendTableState"):
                break;
            case (msg.type == "broadcastTableState"):
                break;
            case (msg.type == "endTurn"):
                break;
            case (msg.type == "broadcastValidation"):
                break;
            case (msg.type == "broadcastNewTile"):
                break;
            case (msg.type == "broadcastNewTurn"):
                break;
            case (msg.type == "sendTimerEnded"):
                break;
            case (msg.type == "sendTableRequest"):
                break;
            case (msg.type == "broadcastTableReset"):
                break;
            case (msg.type == "sendChatMessage"):
                break;
            case (msg.type == "broadcastChatMessage"):
                break;
            case (msg.type == "sendReaction"):
                break;
            case (msg.type == "broadcastReaction"):
                break;
            case (msg.type == "broadcastEndRound"):
                break;
            case (msg.type == "broadcastReturnLobby"):
                break;
            case (msg.type == "broadcastEndOfGame"):
                break;
            case (msg.type == "broadcastDisconnect"):
                break;
            case (msg.type == "broadcastPauseGame"):
                break;
            case (msg.type == "rejoinLobbyRequest"):
                break;
            case (msg.type == "broadcastFailedReconnect"):
                break;
            case (msg.type == "broadcastResumeGame"):
                break;
            case (msg.type == "broadcastShutdown"):
                break;
            }
        }

        // TODO: end of todo

        localQ.pop();
    }
}
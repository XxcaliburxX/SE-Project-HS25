#include <iostream>
#include <nlohmann/json.hpp>
#include "server/messageHandler.h"
#include "common/customTypes.h"
#include "common/tableSet.h"
#include "common/tile.h"
#include "server/lobbyManager.h"
#include "server/lobby.h"
#include "server/playerServerInfo.h"

/**
* @file messageHandler.cpp
* @brief Implementation of the MessageHandler class for handling server messages.
* This class processes incoming messages from clients, manages player disconnections,
* and interacts with the LobbyManager to handle lobby-related actions.
*/

MessageHandler::MessageHandler() = default;
MessageHandler::~MessageHandler() = default;

/**
* @brief Sets the broadcaster function used to send messages to clients.
* @param fn The broadcaster function to be used.
* This function is stored and also passed to the LobbyManager if it exists.
*/
void MessageHandler::setBroadcastFunction(BroadcasterFn fn) {
    broadcaster = std::move(fn);

    if (lobbyManager && broadcaster) lobbyManager->setBroadcaster(broadcaster);

    if (reconnectManager && broadcaster) reconnectManager->setBroadcaster(broadcaster);
}

/**
* @brief Sets the LobbyManager for the MessageHandler.
* @param lm Pointer to the LobbyManager instance.
* This function stores the LobbyManager and also sets the broadcaster function
* in the LobbyManager if both exist.
*/
void MessageHandler::setLobbyManager(LobbyManager* lm) {
    lobbyManager = lm;

    if (broadcaster && lobbyManager) lobbyManager->setBroadcaster(broadcaster);
}

/**
       * @brief Sets the ReconnectManager for the MessageHandler.
       * @param rm Pointer to the ReconnectManager instance.
       * This function stores the ReconnectManager and also sets the broadcaster function
       * in the ReconnectManager if both exist.
       */
void MessageHandler::setReconnectManager(ReconnectManager* rm) {
    reconnectManager = rm;

    if (broadcaster && reconnectManager) reconnectManager->setBroadcaster(broadcaster);
}

/**
* @brief Notifies the MessageHandler of a player disconnection.
* @param playerId The ID of the disconnected player.
* This function adds the player ID to a thread-safe queue for processing.
*/
void MessageHandler::notifyDisconnect(int playerId) {
    std::lock_guard<std::mutex> lock(disconnectMutex);
    disconnectQueue.push(playerId);
}


/**
* @brief Adds a message to the processing queue.
* @param msg The message to add.
* This function adds the message to a thread-safe queue for processing.
*/
void MessageHandler::addMessage(const Message& msg) {
    {
        std::lock_guard<std::mutex> lock(queueMutex);
        queue.push(msg);
    }
}

/**
* @brief Sends a message to specified clients.
* @param msg The message to send.
* @param broadcastList List of client IDs to send the message to.
* This function uses the stored broadcaster function to send messages.
*/
void MessageHandler::sendToClients(const Message& msg, const std::vector<int>& broadcastList) {
    if (!broadcaster) {
        std::cerr << "MessageHandler: broadcaster does not exist, cannot send messages!" << std::endl;
        return;
    }

    broadcaster(msg, broadcastList);
}

/**
* @brief Sends a server message to a specific player.
* @param playerId The ID of the player to send the message to.
* @param text The text of the server message.
* This function constructs a SERVERMESSAGE and sends it to the specified player.
*/
void MessageHandler::sendServerMsgTo(int playerId, const std::string& text) {
    Message msg;
    msg.type = rummikub::common::MessageType::SERVERMESSAGE;
    msg.payload = nlohmann::json::object();
    msg.payload["text"] = text;
    sendToClients(msg, std::vector<int>{playerId});
}

/**
* @brief Handles incoming messages and player disconnections.
* This function processes all messages in the queue and handles player disconnections
* by interacting with the LobbyManager as necessary.
*/
void MessageHandler::handleMessages() {
    std::queue<int> localDisconnect;

    {
        std::lock_guard<std::mutex> lock(disconnectMutex);
        std::swap(localDisconnect, disconnectQueue);
    }

    while (!localDisconnect.empty()) {
        int pid = localDisconnect.front();
        localDisconnect.pop();

        if (reconnectManager) {
            reconnectManager->onPlayerDisconnected(pid);
        } else if (lobbyManager) {
            lobbyManager->handlePlayerDisconnect(pid);
        }
    }

    std::queue<Message> localQ;

    {
        std::lock_guard<std::mutex> lock(queueMutex);
        std::swap(localQ, queue);
    }

    while (!localQ.empty()) {
        Message msg = localQ.front();
        
        //Check message payload
        if(msg.payload.is_null()) {
            std::cout << "MessageHandler: received message with null payload from " << msg.sender << std::endl;
            localQ.pop();
            continue;
        }

        //TODO add all message handling here (Client --> Server)
        if(msg.type == rummikub::common::MessageType::HEARTBEAT) {
            std::cout << "MessageHandler: received HEARTBEAT from player " << msg.sender << std::endl;
            //TODO handle heartbeat
        } else if(msg.type == rummikub::common::MessageType::SERVERMESSAGE) {
            std::cout << "MessageHandler: received SERVERMESSAGE from player " << msg.sender << ": " << msg.payload["text"] << std::endl;
        } else if(msg.type == rummikub::common::MessageType::JOINLOBBYREQUEST) {
            std::cout << "MessageHandler: received JOINLOBBYREQUEST from player " << msg.sender << std::endl;

            std::string lobbyId = msg.payload.value("lobbyId", std::string(""));
            std::string playerName = msg.payload.value("playerName", std::string("player"));
            std::string lobbyPassword = msg.payload.value("password", std::string(""));
            std::string avatar = msg.payload.value("avatar", std::string(""));

            if (!lobbyManager) {
                Message errorMsg;
                errorMsg.type = rummikub::common::MessageType::SERVERMESSAGE;
                errorMsg.payload = nlohmann::json::object();
                errorMsg.payload["text"] = "Server error: LobbyManager not available";
                sendToClients(errorMsg, std::vector<int>{msg.sender});
            } else {
                Lobby* l = lobbyManager->getLobby(lobbyId);

                if (!l) {
                    Message errorMsg;
                    errorMsg.type = rummikub::common::MessageType::SERVERMESSAGE;
                    errorMsg.payload = nlohmann::json::object();
                    errorMsg.payload["text"] = "Server error: Lobby not found";
                    sendToClients(errorMsg, std::vector<int>{msg.sender});
                } else {
                    bool handledReconnect = false;

                    if (reconnectManager) {
                        int previousPlayerId = l->findDisconnectedPlayer(playerName);

                        if (previousPlayerId >= 0 && reconnectManager->canRejoinPlayer(previousPlayerId, lobbyId)) {
                            if (!connectionManager) {
                                sendServerMsgTo(msg.sender, "Server error: ConnectionManager not available");
                            } else {
                                bool reassigned = connectionManager->reassignPlayerId(msg.sender, previousPlayerId);

                                if (!reassigned) {
                                    sendServerMsgTo(msg.sender, "Internal error: could not rebind connection.");
                                } else {
                                    std::cout << "MessageHandler: player " << msg.sender << " reconnected as existing player " << previousPlayerId << " in lobby " << lobbyId << std::endl;

                                    l->markPlayerConnected(previousPlayerId, true);
                                    reconnectManager->clearPending(previousPlayerId);

                                    {
                                        Message infoMsg;
                                        infoMsg.type = rummikub::common::MessageType::SENDPLAYERINFO;
                                        infoMsg.payload = nlohmann::json::object();
                                        infoMsg.payload["playerId"]   = previousPlayerId;
                                        infoMsg.payload["playerName"] = playerName;
                                        infoMsg.payload["lobbyId"]    = lobbyId;

                                        sendToClients(infoMsg, std::vector<int>{previousPlayerId});
                                    }

                                    if (l->getState() == Lobby::State::RUNNING) {
                                        Game* g = l->getGame();
                                        if (!g) {
                                            sendServerMsgTo(previousPlayerId, "Server error: Game not found");
                                        } else {
                                            l->updateGameState(previousPlayerId);
                                            l->sendPrivateState(previousPlayerId);

                                            if (!reconnectManager->hasPendingLobby(lobbyId)) {
                                                g->resumeGame();

                                                Message resumeMsg;
                                                resumeMsg.type = rummikub::common::MessageType::BROADCASTRESUMEGAME;
                                                resumeMsg.payload["lobbyId"] = lobbyId;
                                                sendToClients(resumeMsg, l->getPlayerIdsExcept(-1));
                                            }
                                        }
                                    } else {
                                        if (!reconnectManager->hasPendingLobby(lobbyId)) {
                                            l->setReconnectWindowOpen(false, 0);
                                            l->broadcastPlayers();
                                            l->broadcastSettings();

                                            sendServerMsgTo(previousPlayerId, "Rejoined lobby successfully");
                                        }
                                    }
                                }
                            }

                            handledReconnect = true;
                        }
                    }

                    if (!handledReconnect) {
                        PlayerServerInfo newPlayer(msg.sender, playerName, false, false, true, false);
                        newPlayer.setAvatar(avatar);
                        std::string errorTxt;

                        bool success = l->addPlayer(newPlayer, lobbyPassword, errorTxt);
                        if (!success) {
                            Message errorMsg;
                            errorMsg.type = rummikub::common::MessageType::SERVERMESSAGE;
                            errorMsg.payload = nlohmann::json::object();
                            errorMsg.payload["text"] = errorTxt;
                            sendToClients(errorMsg, std::vector<int>{msg.sender});
                        } else {
                            std::cout << "MessageHandler: player " << msg.sender << " joined lobby " << lobbyId << std::endl;

                            Message infoMsg;
                            infoMsg.type = rummikub::common::MessageType::SENDPLAYERINFO;
                            infoMsg.payload = nlohmann::json::object();
                            infoMsg.payload["playerId"]   = msg.sender;
                            infoMsg.payload["playerName"] = playerName;
                            infoMsg.payload["lobbyId"]    = lobbyId;

                            sendToClients(infoMsg, std::vector<int>{msg.sender});
                        }
                    }
                }
            }

        } else if(msg.type == rummikub::common::MessageType::HOSTLOBBYREQUEST) {
            std::cout << "MessageHandler: received HOSTLOBBYREQUEST from player " << msg.sender << std::endl;

            std::string username = msg.payload.value("username", std::string("player"));
            std::string lobbyName = msg.payload.value("name", std::string("Lobby"));
            std::string lobbyPassword = msg.payload.value("password", std::string(""));
            std::string avatar = msg.payload.value("avatar", std::string(""));

            if (!lobbyManager) {
                Message errorMsg;
                errorMsg.type = rummikub::common::MessageType::SERVERMESSAGE;
                errorMsg.payload = nlohmann::json::object();
                errorMsg.payload["text"] = "Server error: LobbyManager not available";
                sendToClients(errorMsg, std::vector<int>{msg.sender});
            } else {
                int currentActive = lobbyManager->getActiveLobbies();

                // we allow max 4 active lobbies
                if (currentActive >= 4) {
                    Message errorMsg;
                    errorMsg.type = rummikub::common::MessageType::SERVERMESSAGE;
                    errorMsg.payload = nlohmann::json::object();
                    errorMsg.payload["text"] = "Maximum active lobbies reached";
                    sendToClients(errorMsg, std::vector<int>{msg.sender});
                } else {
                    std::string lobbyId = lobbyManager->createLobby(msg.sender, username, lobbyName, lobbyPassword, avatar);
                    std::cout << "MessageHandler: created lobby " << lobbyId << " for player " << msg.sender << std::endl;

                    Message infoMsg;
                    infoMsg.type = rummikub::common::MessageType::SENDPLAYERINFO;
                    infoMsg.payload = nlohmann::json::object();
                    infoMsg.payload["playerId"] = msg.sender;
                    infoMsg.payload["playerName"] = username;
                    infoMsg.payload["lobbyId"] = lobbyId;

                    sendToClients(infoMsg, std::vector<int>{msg.sender});
                }
            }

        } else if(msg.type == rummikub::common::MessageType::GETLOBBIESREQUEST) {
            std::cout << "MessageHandler: received GETLOBBIESREQUEST from player " << msg.sender << std::endl;

            if (!lobbyManager) {
                Message errorMsg;
                errorMsg.type = rummikub::common::MessageType::SERVERMESSAGE;
                errorMsg.payload = nlohmann::json::object();
                errorMsg.payload["text"] = "Server error: LobbyManager not available";
                sendToClients(errorMsg, std::vector<int>{msg.sender});
            } else {
                lobbyManager->broadcastLobbyList(std::vector<int>{msg.sender});
                std::cout << "MessageHandler: broadcasting lobby list to player " << msg.sender << std::endl;
            }

        } else if(msg.type == rummikub::common::MessageType::READYSTATUS) {
            std::cout << "MessageHandler: received READYSTATUS from " << msg.sender << std::endl;

            std::string lobbyId = msg.payload.value("lobbyId", std::string(""));
            bool ready = msg.payload.value("isReady", false);

            if (!lobbyManager) {
                Message errorMsg;
                errorMsg.type = rummikub::common::MessageType::SERVERMESSAGE;
                errorMsg.payload = nlohmann::json::object();
                errorMsg.payload["text"] = "Server error: LobbyManager not available";
                sendToClients(errorMsg, std::vector<int>{msg.sender});
            } else {
                Lobby* l = lobbyManager->getLobby(lobbyId);

                if (!l) {
                    Message errorMsg;
                    errorMsg.type = rummikub::common::MessageType::SERVERMESSAGE;
                    errorMsg.payload = nlohmann::json::object();
                    errorMsg.payload["text"] = "Server error: Lobby not found";
                    sendToClients(errorMsg, std::vector<int>{msg.sender});
                } else {
                    l->setReady(msg.sender, ready);
                }
            }

        } else if(msg.type == rummikub::common::MessageType::NOTIFYREADYUP) {
            std::cout << "MessageHandler: received NOTIFYREADYUP from " << msg.sender << std::endl;

            std::string lobbyId = msg.payload.value("lobbyId", std::string(""));

            if (!lobbyManager) {
                Message errorMsg;
                errorMsg.type = rummikub::common::MessageType::SERVERMESSAGE;
                errorMsg.payload = nlohmann::json::object();
                errorMsg.payload["text"] = "Server error: LobbyManager not available";
                sendToClients(errorMsg, std::vector<int>{msg.sender});
            } else {
                Lobby* l = lobbyManager->getLobby(lobbyId);

                if (!l) {
                    Message errorMsg;
                    errorMsg.type = rummikub::common::MessageType::SERVERMESSAGE;
                    errorMsg.payload = nlohmann::json::object();
                    errorMsg.payload["text"] = "Server error: Lobby not found";
                    sendToClients(errorMsg, std::vector<int>{msg.sender});
                } else {
                    l->onReadyUp(msg.sender);
                }
            }

        } else if(msg.type == rummikub::common::MessageType::UPDATESETTINGS) {
            std::cout << "MessageHandler: received UPDATESETTINGS from " << msg.sender << std::endl;

            std::string lobbyId = msg.payload.value("lobbyId", std::string(""));
            int rounds = msg.payload.value("settingsRound", 5);
            int timer = msg.payload.value("settingsTimer", 120);
            bool extreme = msg.payload.value("settingsExtreme", false);

            if (!lobbyManager) {
                Message errorMsg;
                errorMsg.type = rummikub::common::MessageType::SERVERMESSAGE;
                errorMsg.payload = nlohmann::json::object();
                errorMsg.payload["text"] = "Server error: LobbyManager not available";
                sendToClients(errorMsg, std::vector<int>{msg.sender});
            } else {
                Lobby* l = lobbyManager->getLobby(lobbyId);

                if (!l) {
                    Message errorMsg;
                    errorMsg.type = rummikub::common::MessageType::SERVERMESSAGE;
                    errorMsg.payload = nlohmann::json::object();
                    errorMsg.payload["text"] = "Server error: Lobby not found";
                    sendToClients(errorMsg, std::vector<int>{msg.sender});
                } else {
                    l->updateSettings(msg.sender, std::make_tuple(rounds, timer, extreme));
                }
            }

        } else if(msg.type == rummikub::common::MessageType::REMOVEPLAYER) {
            std::cout << "MessageHandler: received REMOVEPLAYER from player " << msg.sender << std::endl;

            std::string lobbyId = msg.payload.value("lobbyId", std::string(""));
            int targetId = msg.payload.value("playerId", -1);
            std::string reason = msg.payload.value("reason", std::string(""));

            if (!lobbyManager) {
                Message errorMsg;
                errorMsg.type = rummikub::common::MessageType::SERVERMESSAGE;
                errorMsg.payload = nlohmann::json::object();
                errorMsg.payload["text"] = "Server error: LobbyManager not available";
                sendToClients(errorMsg, std::vector<int>{msg.sender});
            } else {
                Lobby* l = lobbyManager->getLobby(lobbyId);

                if (!l) {
                    Message errorMsg;
                    errorMsg.type = rummikub::common::MessageType::SERVERMESSAGE;
                    errorMsg.payload = nlohmann::json::object();
                    errorMsg.payload["text"] = "Server error: Lobby not found";
                    sendToClients(errorMsg, std::vector<int>{msg.sender});
                } else {
                    std::string errorTxt;
                    bool success = l->kickPlayer(msg.sender, targetId, reason, errorTxt);
                    if (!success) {
                        Message errorMsg;
                        errorMsg.type = rummikub::common::MessageType::SERVERMESSAGE;
                        errorMsg.payload = nlohmann::json::object();
                        errorMsg.payload["text"] = errorTxt;
                        sendToClients(errorMsg, std::vector<int>{msg.sender});
                    }
                }
            }

        } else if(msg.type == rummikub::common::MessageType::SENDLEAVELOBBY) {
            std::cout << "MessageHandler: received SENDLEAVELOBBY from player " << msg.sender << std::endl;

            std::string lobbyId = msg.payload.value("lobbyId", std::string(""));

            if (!lobbyManager) {
                Message errorMsg;
                errorMsg.type = rummikub::common::MessageType::SERVERMESSAGE;
                errorMsg.payload = nlohmann::json::object();
                errorMsg.payload["text"] = "Server error: LobbyManager not available";
                sendToClients(errorMsg, std::vector<int>{msg.sender});
            } else {
                Lobby* l = lobbyManager->getLobby(lobbyId);

                if (!l) {
                    Message errorMsg;
                    errorMsg.type = rummikub::common::MessageType::SERVERMESSAGE;
                    errorMsg.payload = nlohmann::json::object();
                    errorMsg.payload["text"] = "Server error: Lobby not found";
                    sendToClients(errorMsg, std::vector<int>{msg.sender});
                } else {
                    bool isEmptyNow = l->playerExit(msg.sender, "left the lobby");
                    if (isEmptyNow) {
                        lobbyManager->closeLobby(lobbyId);
                        std::cout << "MessageHandler: lobby " << lobbyId << " deleted, no more players" << std::endl;
                    }
                }
            }

        } else if(msg.type == rummikub::common::MessageType::GETLEADERBOARD) {
            std::cout << "MessageHandler: received GETLEADERBOARD from " << msg.sender << std::endl;

            std::string lobbyId = msg.payload.value("lobbyId", std::string(""));

            if (!lobbyManager) {
                Message errorMsg;
                errorMsg.type = rummikub::common::MessageType::SERVERMESSAGE;
                errorMsg.payload = nlohmann::json::object();
                errorMsg.payload["text"] = "Server error: LobbyManager not available";
                sendToClients(errorMsg, std::vector<int>{msg.sender});
            } else {
                Lobby* l = lobbyManager->getLobby(lobbyId);

                if (!l) {
                    Message errorMsg;
                    errorMsg.type = rummikub::common::MessageType::SERVERMESSAGE;
                    errorMsg.payload = nlohmann::json::object();
                    errorMsg.payload["text"] = "Server error: Lobby not found";
                    sendToClients(errorMsg, std::vector<int>{msg.sender});
                } else {
                    l->onLeaderBoard(msg.sender);
                }
            }

        } else if(msg.type == rummikub::common::MessageType::GETPLAYERSREQUEST) {
            std::cout << "MessageHandler: received GETPLAYERSREQUEST from " << msg.sender << std::endl;

            std::string lobbyId = msg.payload.value("lobbyId", std::string(""));

            if (!lobbyManager) {
                Message errorMsg;
                errorMsg.type = rummikub::common::MessageType::SERVERMESSAGE;
                errorMsg.payload = nlohmann::json::object();
                errorMsg.payload["text"] = "Server error: LobbyManager not available";
                sendToClients(errorMsg, std::vector<int>{msg.sender});
            } else {
                Lobby* l = lobbyManager->getLobby(lobbyId);

                if (!l) {
                    Message errorMsg;
                    errorMsg.type = rummikub::common::MessageType::SERVERMESSAGE;
                    errorMsg.payload = nlohmann::json::object();
                    errorMsg.payload["text"] = "Server error: Lobby not found";
                    sendToClients(errorMsg, std::vector<int>{msg.sender});
                } else {
                    l->broadcastPlayers();
                }
            }

        } else if(msg.type == rummikub::common::MessageType::GAMESTART) {
            std::cout << "MessageHandler: received GAMESTART from " << msg.sender << std::endl;

            std::string lobbyId = msg.payload.value("lobbyId", std::string(""));

            if (!lobbyManager) {
                Message errorMsg;
                errorMsg.type = rummikub::common::MessageType::SERVERMESSAGE;
                errorMsg.payload = nlohmann::json::object();
                errorMsg.payload["text"] = "Server error: LobbyManager not available";
                sendToClients(errorMsg, std::vector<int>{msg.sender});
            } else {
                Lobby* l = lobbyManager->getLobby(lobbyId);

                if (!l) {
                    Message errorMsg;
                    errorMsg.type = rummikub::common::MessageType::SERVERMESSAGE;
                    errorMsg.payload = nlohmann::json::object();
                    errorMsg.payload["text"] = "Server error: Lobby not found";
                    sendToClients(errorMsg, std::vector<int>{msg.sender});
                } else {
                    l->startGame(msg.sender);
                }
            }

        } else if(msg.type == rummikub::common::MessageType::GETGAMESTATE) {
            std::cout << "MessageHandler: received GETGAMESTATE from " << msg.sender << std::endl;

            std::string lobbyId = msg.payload.value("lobbyId", std::string(""));

            if (!lobbyManager) {
                Message errorMsg;
                errorMsg.type = rummikub::common::MessageType::SERVERMESSAGE;
                errorMsg.payload = nlohmann::json::object();
                errorMsg.payload["text"] = "Server error: LobbyManager not available";
                sendToClients(errorMsg, std::vector<int>{msg.sender});
            } else {
                Lobby* l = lobbyManager->getLobby(lobbyId);

                if (!l) {
                    Message errorMsg;
                    errorMsg.type = rummikub::common::MessageType::SERVERMESSAGE;
                    errorMsg.payload = nlohmann::json::object();
                    errorMsg.payload["text"] = "Server error: Lobby not found";
                    sendToClients(errorMsg, std::vector<int>{msg.sender});
                } else {
                    l->updateGameState(msg.sender);
                    l->sendPrivateState(msg.sender);
                }
            }

        } else if(msg.type == rummikub::common::MessageType::SENDTABLESTATE) {
            std::cout << "MessageHandler: received SENDTABLESTATE from " << msg.sender << std::endl;

            std::string lobbyId = msg.payload.value("lobbyId", std::string(""));

            std::vector<rummikub::common::TableSet> newTable;
            newTable.reserve(msg.payload["table"].size());

            for (const auto& setJson : msg.payload["table"]) {
                newTable.push_back(setJson.get<rummikub::common::TableSet>());
            }

            std::vector<rummikub::common::Tile> newRack;
            newRack.reserve(msg.payload["rack"].size());

            for (const auto& tileJson : msg.payload["rack"]) {
                newRack.push_back(tileJson.get<rummikub::common::Tile>());
            }

            if (!lobbyManager) {
                sendServerMsgTo(msg.sender, "Server error: LobbyManager not available");
            } else {
                Lobby* l = lobbyManager->getLobby(lobbyId);

                if (!l) {
                    sendServerMsgTo(msg.sender, "Server error: Lobby not found");
                } else {
                    std::string err;
                    Game* g = l->getGame();
                    if (!g) {
                        sendServerMsgTo(msg.sender, "Server error: Game not found");
                    } else {
                        if (!g->applyClientState(msg.sender, newTable, newRack, err)) {
                            sendServerMsgTo(msg.sender, err);
                        }
                    }

                    l->updateGameState(-1);
                    //l->sendPrivateState(msg.sender);
                }
            }
        
        } else if(msg.type == rummikub::common::MessageType::ENDTURN) {
            std::cout << "MessageHandler: received ENDTURN from " << msg.sender << std::endl;

            std::string lobbyId = msg.payload.value("lobbyId", std::string(""));

            if (!lobbyManager) {
                sendServerMsgTo(msg.sender, "Server error: LobbyManager not available");
            } else {
                Lobby* l = lobbyManager->getLobby(lobbyId);

                if (!l) {
                    sendServerMsgTo(msg.sender, "Server error: Lobby not found");
                } else {
                    Game* g = l->getGame();
                    if (!g) {
                        sendServerMsgTo(msg.sender, "Server error: Game not found");
                    } else {
                        g->endTurn(msg.sender);
                    }
                }
            }

        } else if(msg.type == rummikub::common::MessageType::SENDTIMERENDED) {
            std::cout << "MessageHandler: received SENDTIMERENDED from " << msg.sender << std::endl;

            std::string lobbyId = msg.payload.value("lobbyId", std::string(""));

            if (!lobbyManager) {
                sendServerMsgTo(msg.sender, "Server error: LobbyManager not available");
            } else {
                Lobby* l = lobbyManager->getLobby(lobbyId);

                if (!l) {
                    sendServerMsgTo(msg.sender, "Server error: Lobby not found");
                } else {
                    Game* g = l->getGame();
                    if (!g) {
                        sendServerMsgTo(msg.sender, "Server error: Game not found");
                    } else {
                        g->endTurn(msg.sender);
                    }
                }
            }

        } else if(msg.type == rummikub::common::MessageType::SENDTABLERESET) {
            std::cout << "MessageHandler: received SENDTABLERESET from " << msg.sender << std::endl;

            std::string lobbyId = msg.payload.value("lobbyId", std::string(""));

            if (!lobbyManager) {
                sendServerMsgTo(msg.sender, "Server error: LobbyManager not available");
            } else {
                Lobby* l = lobbyManager->getLobby(lobbyId);

                if (!l) {
                    sendServerMsgTo(msg.sender, "Server error: Lobby not found");
                } else {
                    Game* g = l->getGame();
                    if (!g) {
                        sendServerMsgTo(msg.sender, "Server error: Game not found");
                    } else {
                        g->resetTable(msg.sender);
                    }
                    l->sendPrivateState(msg.sender);
                    l->updateGameState(-1);
                }
            }

        } else if(msg.type == rummikub::common::MessageType::SENDCHATMESSAGE) {
            std::cout << "MessageHandler: received SENDCHATMESSAGE from " << msg.sender << std::endl;

            std::string lobbyId = msg.payload.value("lobbyId", std::string(""));
            std::string text    = msg.payload.value("text", std::string(""));

            if (!lobbyManager) {
                sendServerMsgTo(msg.sender, "Server error: LobbyManager not available");
            } else {
                Lobby* l = lobbyManager->getLobby(lobbyId);

                if (!l) {
                    sendServerMsgTo(msg.sender, "Server error: Lobby not found");
                } else {
                    l->broadcastChatMessage(msg.sender, text);
                }
            }

        } else if(msg.type == rummikub::common::MessageType::SENDREACTION) {
            std::cout << "MessageHandler: received SENDREACTION from " << msg.sender << std::endl;
            //TODO handle send reaction
        }/* else if(msg.type == rummikub::common::MessageType::REJOINLOBBYREQUEST) {
            std::cout << "MessageHandler: received REJOINLOBBYREQUEST from " << msg.sender << std::endl;

            std::string lobbyId = msg.payload.value("lobbyId", std::string(""));
            int previousPlayerId = msg.payload.value("playerId", -1);

            if (!lobbyManager) {
                sendServerMsgTo(msg.sender, "Server error: LobbyManager not available");
            } else if (!reconnectManager) {
                sendServerMsgTo(msg.sender, "Server error: ReconnectManager not available");
            } else {
                Lobby* l = lobbyManager->getLobby(lobbyId);

                if (!l || !l->hasPlayer(previousPlayerId)) {
                    sendServerMsgTo(msg.sender, "Cannot reconnect: Lobby or player not found.");
                } else {
                    // verify window is still open for this player
                    bool ok = reconnectManager->onRejoinRequest(msg.sender, previousPlayerId, lobbyId);
                    if (!ok) {
                        sendServerMsgTo(msg.sender, "Reconnect window expired or invalid.");
                    } else {
                        // Rebind this connection to original playerId
                        if (connectionManager) {
                            bool reassigned = connectionManager->reassignPlayerId(msg.sender, previousPlayerId);

                            if (!reassigned) {
                                sendServerMsgTo(msg.sender, "Internal error: could not rebind connection.");
                                reconnectManager->clearPending(previousPlayerId);
                            } else {

                                if (l->getState() == Lobby::State::RUNNING) {
                                    Game* g = l->getGame();
                                    if (!g) {
                                        sendServerMsgTo(previousPlayerId, "Server error: Game not found");
                                    } else {
                                        l->updateGameState(previousPlayerId);
                                        l->sendPrivateState(previousPlayerId);

                                        if (!reconnectManager->hasPendingLobby(lobbyId)) {
                                            g->resumeGame();

                                            Message msg;
                                            msg.type = rummikub::common::MessageType::BROADCASTRESUMEGAME;
                                            msg.payload["lobbyId"] = lobbyId;
                                            sendToClients(msg, l->getPlayerIdsExcept(-1));
                                        }
                                    }
                                } else {
                                    l->setReconnectWindowOpen(false, 0);


                                    l->broadcastPlayers();
                                    l->broadcastSettings();

                                    sendServerMsgTo(previousPlayerId, "Rejoined lobby successfully");
                                }
                            }
                        } else {
                            sendServerMsgTo(msg.sender, "Server error: ConnectionManager not available");
                            reconnectManager->clearPending(previousPlayerId);
                        }
                    }
                }
            }
        }*/
        //TODO handle other message types        
        else {
            std::cout << "MessageHandler: received unknown message type: " << msg.type << std::endl;
        }

        localQ.pop();
    }

    if (reconnectManager) {
        reconnectManager->tick();
    }
}
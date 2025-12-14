#include <iostream>
#include <ctime>
#include "client/messageHandler.h"
#include "clientApp.h"
#include "networkClient.h"
#include "client/panels/lobbylistPanel.h"
#include "uiController.h"
#include "common/message.h"
#include "client/panels/lobbyInfo.h"
#include "client/panels/lobbyPanel.h"

#include "panels/gamePanel.h"
#include "common/tile.h"
#include "common/tableSet.h"

/**
* @file messageHandler.cpp
* @brief Implementation of the MessageHandler class responsible for processing incoming messages.
*/

/**
* @brief Constructor for MessageHandler.
* @param app Pointer to the ClientApp instance.
*/
MessageHandler::MessageHandler(ClientApp* app) : clientApp(app) {}

/**
* @brief Adds a message to the processing queue.
* @param msg The message to be added.
*/
void MessageHandler::addMessage(const Message& msg) {
    std::lock_guard<std::mutex> lock(queueMutex);
    queue.push(msg);
}

// called in the main loop of ui controller
/// @brief Processes all messages in the queue.
/// Handles all messages received from the server and updates the client state accordingly.
void MessageHandler::handleMessages() {
    std::queue<Message> localQ;

    {
        std::lock_guard<std::mutex> lock(queueMutex);
        std::swap(localQ, queue);
    }

    while (!localQ.empty()) {
        Message msg = localQ.front();

        if (!clientApp) {
            localQ.pop();
            continue;
        }

        // TODO: add all message handling here
        // All Server --> Client messages
        // Check emptiness, if okay move on to switch-case handling of messages
        
        if(msg.payload.is_null()) {
            std::cout << "MessageHandler: received message with null payload from " << msg.sender << std::endl;
            localQ.pop();
            continue;
        }

        
        if(msg.type == rummikub::common::MessageType::HOSTLOBBYDETAILS) {
            std::cout << "MessageHandler: received HOSTLOBBYDETAILS from " << msg.sender << std::endl;
            
            //std::string lobbyName = msg.payload.value("lobbyName", std::string(""));
            //int playerId = msg.payload["playerId"].get<int>();
            //std::string lobbyId = msg.payload.value("lobbyId", std::string(""));
            
            if (clientApp) {
                if (msg.payload.contains("playerId")) {
                    int playerId = msg.payload["playerId"].get<int>();
                    clientApp->setLocalId(playerId);
                }
                if(msg.payload.contains("lobbyId")){
                    std::string lobbyId = msg.payload["lobbyId"].get<std::string>();
                    clientApp->setLocalLobbyId(lobbyId);
                }
                if(msg.payload.contains("lobbyName")){
                    std::string lobbyName = msg.payload["lobbyName"].get<std::string>();
                    clientApp->setLocalLobbyName(lobbyName);
                }
            }

            if (msg.payload.contains("settings") && msg.payload["settings"].is_object()) {
                const auto& s = msg.payload["settings"];

                int rounds      = s.value("settingsRound", 3);
                int timerLength = s.value("settingsTimer", 60);
                bool extremeMode = s.value("settingsExtreme", false);

                Panel* panel = clientApp->getUiController()->getPanel("lobby");
                if (panel) {
                    auto* lobbyPanel = dynamic_cast<LobbyPanel*>(panel);
                    if (lobbyPanel) {
                        lobbyPanel->onSettingsUpdate(rounds, timerLength, extremeMode);
                    }
                }
            }

            clientApp->getUiController()->switchToPanel("lobby");
        }    

        else if (msg.type == rummikub::common::MessageType::SENDPLAYERINFO) {
            std::cout << "MessageHandler: received SENDPLAYERINFO from " << msg.sender << std::endl;

            // no need for contains checks XD
            std::string username = msg.payload["playerName"].get<std::string>();
            int playerId = msg.payload["playerId"].get<int>();
            std::string lobbyId = msg.payload["lobbyId"].get<std::string>();

            clientApp->setLocalName(username);
            clientApp->setLocalId(playerId);
            clientApp->setLocalLobbyId(lobbyId);
        }
        else if(msg.type == rummikub::common::MessageType::LOBBIESDETAILS) {
            std::cout << "MessageHandler: received LOBBIESDETAILS from " << msg.sender << std::endl;
            std::vector<LobbyInfo> newLobbyList;
            const auto& payload = msg.payload;

            // Check if the payload contains the "lobbies" array
            if (msg.payload.contains("lobbies") && msg.payload["lobbies"].is_array()) {
                
                // Iterate over the array of lobbies
                for (const auto& lobby : msg.payload["lobbies"]) {
                    // Check if all required fields exist and have the correct type
                    if (lobby.contains("id") && lobby["id"].is_string() &&
                        lobby.contains("name") && lobby["name"].is_string() &&
                        lobby.contains("players") && lobby["players"].is_number_integer() &&
                        lobby.contains("state") && lobby["state"].is_string()) {
                        // Extract the details
                        std::string id = lobby["id"].get<std::string>();
                        std::string name = lobby["name"].get<std::string>();
                        int players = lobby["players"].get<int>();
                        std::string state = lobby["state"].get<std::string>();

                        LobbyInfo info = {
                            id,      // Assuming LobbyInfo has members: id, name, players, state
                            name,
                            players,
                            state
                        };
            
                        // Add the new LobbyInfo object to the vector
                        newLobbyList.push_back(info);
                    }
                }
            }

            Panel* panel = clientApp->getUiController()->getPanel("lobbylist");

            if (panel) {
                auto* lobbyListPanel = dynamic_cast<LobbylistPanel*>(panel);

                if (lobbyListPanel) {
                    lobbyListPanel->onLobbiesInfo(newLobbyList);
                    clientApp->getUiController()->switchToPanel("lobbylist");
                } else {
                    std::cerr << "MessageHandler: lobbylist panel exists but has wrong type" << std::endl;
                }
            }
        }
        else if(msg.type == rummikub::common::MessageType::JOINLOBBYDETAILS) {
            std::cout << "MessageHandler: received JOINLOBBYDETAILS from " << msg.sender << std::endl;

            std::string lobbyId = msg.payload["lobbyId"].get<std::string>();
            std::string lobbyName = msg.payload["lobbyName"].get<std::string>();

            clientApp->setLocalLobbyName(lobbyName);
            clientApp->setLocalLobbyId(lobbyId);

            if (msg.payload.contains("players") && msg.payload["players"].is_array()) {
                std::vector<rummikub::common::PlayerInfo> players;
                int hostId = -1;

                for (const auto& playerJson : msg.payload["players"]) {
                    rummikub::common::PlayerInfo p;
                    p.id          = playerJson.value("playerId", -1);
                    p.name        = playerJson.value("playerName", "Unknown");
                    p.isHost      = playerJson.value("isHost", false);
                    p.isReady     = playerJson.value("isReady", false);
                    p.isConnected = playerJson.value("isConnected", true);
                    p.isAI        = playerJson.value("isAI", false);
                    p.avatar      = playerJson.value("avatar", std::string(""));

                    if (p.isHost) hostId = p.id;
                    players.push_back(p);
                }

                if (auto* lobbyPanel = dynamic_cast<LobbyPanel*>(clientApp->getUiController()->getPanel("lobby"))) {
                    lobbyPanel->onPlayerListUpdate(players, hostId);
                }

                if (auto* gamePanel = dynamic_cast<GamePanel*>(clientApp->getUiController()->getPanel("game"))) {
                    std::vector<GamePanel::AvatarInfo> avatars;
                    int localId = clientApp->getLocalId();

                    for (const auto& p : players) {
                        GamePanel::AvatarInfo a;
                        a.id = p.id;
                        a.username = p.name;
                        a.rackCount = 0;
                        a.avatarTexture = p.avatar;
                        avatars.push_back(a);
                    }

                    gamePanel->setAvatars(avatars, localId);
                }
            }

            if (msg.payload.contains("settings") && msg.payload["settings"].is_object()) {
                const auto& s = msg.payload["settings"];
                int rounds      = s.value("settingsRound", 3);
                int timerLength = s.value("settingsTimer", 60);
                bool extremeMode = s.value("settingsExtreme", false);

                Panel* panel = clientApp->getUiController()->getPanel("lobby");
                if (panel) {
                    auto* lobbyPanel = dynamic_cast<LobbyPanel*>(panel);
                    if (lobbyPanel) {
                        lobbyPanel->onSettingsUpdate(rounds, timerLength, extremeMode);
                    }
                }
            }

            Panel* panel = clientApp->getUiController()->getPanel("lobbylist");

            if (panel) {
                auto* lobbyListPanel = dynamic_cast<LobbylistPanel*>(panel);

                if (lobbyListPanel) {
                    lobbyListPanel->onJoinLobbySuccess();
                } else {
                    std::cerr << "MessageHandler: lobbylist panel exists but has wrong type" << std::endl;
                }
            }
        }
        else if(msg.type == rummikub::common::MessageType::BROADCASTREADYSTATUS) {
            std::cout << "MessageHandler: received BROADCASTREADYSTATUS from " << msg.sender << std::endl;
            
            if (msg.payload.contains("players") && msg.payload["players"].is_array()) {
                std::map<int, bool> readyStatus;
                
                // Extract ready status for each player
                for (const auto& playerStatus : msg.payload["players"]) {
                    int playerId = playerStatus.value("playerId", -1);
                    bool isReady = playerStatus.value("isReady", false);
                    readyStatus[playerId] = isReady;
                    
                    std::cout << "MessageHandler: player " << playerId << " ready=" << isReady << std::endl;
                }
                
                // Update lobby panel with ready statuses
                Panel* panel = clientApp->getUiController()->getPanel("lobby");
                if (panel) {
                    auto* lobbyPanel = dynamic_cast<LobbyPanel*>(panel);
                    if (lobbyPanel) {
                        lobbyPanel->onReadyStatusUpdate(readyStatus);
                    }
                }
            }
        }


        else if(msg.type == rummikub::common::MessageType::BROADCASTREADYUP) {
            std::cout << "MessageHandler: received BROADCASTREADYUP from " << msg.sender << std::endl;
            
            // Get the lobby panel and call the handler
            Panel* panel = clientApp->getUiController()->getPanel("lobby");
            if (panel) {
                auto* lobbyPanel = dynamic_cast<LobbyPanel*>(panel);
                if (lobbyPanel) {
                    lobbyPanel->onReadyUpBroadcast();
                } else {
                    std::cerr << "MessageHandler: lobby panel exists but has wrong type" << std::endl;
                }
            } else {
                std::cerr << "MessageHandler: lobby panel not found" << std::endl;
            }
        }

        else if(msg.type == rummikub::common::MessageType::BROADCASTSETTINGS) {
            std::cout << "MessageHandler: received BROADCASTSETTINGS from " << msg.sender << std::endl;
            // TODO handle broadcast settings
            if (msg.payload.contains("settings") && msg.payload["settings"].is_object()) {
                int rounds = msg.payload["settings"].value("settingsRound", 3);
                int timerLength = msg.payload["settings"].value("settingsTimer", 60);
                bool extremeMode = msg.payload["settings"].value("settingsExtreme", false);
                
                Panel* panel = clientApp->getUiController()->getPanel("lobby");
                if (panel) {
                    auto* lobbyPanel = dynamic_cast<LobbyPanel*>(panel);
                    if (lobbyPanel) {
                        lobbyPanel->onSettingsUpdate(rounds, timerLength, extremeMode);
                    }
                }
            }
        }

        else if(msg.type == rummikub::common::MessageType::GOTKICKED) {
            std::cout << "MessageHandler: received GOTKICKED from " << msg.sender << std::endl;
            // TODO handle got kicked
        }
        else if(msg.type == rummikub::common::MessageType::BROADCASTLEADERBOARD) {
            std::cout << "MessageHandler: received BROADCASTLEADERBOARD from " << msg.sender << std::endl;
            
            if (msg.payload.contains("leaderboard") && msg.payload["leaderboard"].is_array()) {
                std::vector<LobbyPanel::LeaderboardEntry> entries;
                
                // Extract leaderboard entries
                for (const auto& entry : msg.payload["leaderboard"]) {
                    LobbyPanel::LeaderboardEntry lb;
                    
                    lb.playerId = entry.value("playerId", -1);
                    lb.playerName = entry.value("playerName", "Unknown");
                    lb.totalScore = entry.value("totalScore", 0);
                    
                    // Extract round scores
                    if (entry.contains("roundScores") && entry["roundScores"].is_array()) {
                        for (const auto& score : entry["roundScores"]) {
                            lb.roundScores.push_back(score.get<int>());
                        }
                    }
                    
                    entries.push_back(lb);
                    std::cout << "MessageHandler: leaderboard entry - " << lb.playerName 
                            << " (total: " << lb.totalScore << ")" << std::endl;
                }
                
                // Update lobby panel with leaderboard
                Panel* panel = clientApp->getUiController()->getPanel("lobby");
                if (panel) {
                    auto* lobbyPanel = dynamic_cast<LobbyPanel*>(panel);
                    if (lobbyPanel) {
                        lobbyPanel->onLeaderboardBroadcast(entries);
                    }
                }
            }
        }
        else if(msg.type == rummikub::common::MessageType::BROADCASTPLAYERS) {
            std::cout << "MessageHandler: received BROADCASTPLAYERS from " << msg.sender << std::endl;

            if (msg.payload.contains("players") && msg.payload["players"].is_array()) {
                std::vector<rummikub::common::PlayerInfo> players;
                int hostId = -1;

                // Iterate through all players in the broadcast
                for (const auto& playerJson : msg.payload["players"]) {
                    rummikub::common::PlayerInfo player;
                    player.id = playerJson.value("playerId", -1);
                    player.name = playerJson.value("playerName", "Unknown");
                    player.isHost = playerJson.value("isHost", false);
                    player.isReady = playerJson.value("isReady", false);
                    player.isConnected = playerJson.value("isConnected", true);
                    player.isAI = playerJson.value("isAI", false);
                    player.avatar = playerJson.value("avatar", std::string(""));
                    
                    std::cout << "  - Player: id=" << player.id << ", name=" << player.name 
                            << ", isHost=" << player.isHost << ", isReady=" << player.isReady << std::endl;
                    
                    players.push_back(player);
                    
                    // Track who the host is
                    if (player.isHost) {
                        hostId = player.id;
                    }
                }

                std::cout << "MessageHandler: extracted " << players.size() << " players, hostId=" << hostId << std::endl;

                // Get the lobby panel and update it
                Panel* panel = clientApp->getUiController()->getPanel("lobby");
                if (panel) {
                    auto* lobbyPanel = dynamic_cast<LobbyPanel*>(panel);
                    if (lobbyPanel) {
                        std::cout << "MessageHandler: calling onPlayerListUpdate on LobbyPanel" << std::endl;
                        lobbyPanel->onPlayerListUpdate(players, hostId);
                    } else {
                        std::cerr << "MessageHandler: lobby panel exists but has wrong type" << std::endl;
                    }
                } else {
                    std::cerr << "MessageHandler: lobby panel not found" << std::endl;
                }

                Panel* panel2 = clientApp->getUiController()->getPanel("game");
                if (panel2) {
                    auto* gamePanel = dynamic_cast<GamePanel*>(panel2);
                    if (gamePanel) {
                        std::vector<GamePanel::AvatarInfo> avatars;
                        int localId = clientApp->getLocalId();

                        for (const auto& p : players) {
                            GamePanel::AvatarInfo a;
                            a.id       = p.id;
                            a.username = p.name;
                            a.rackCount = 0;
                            a.avatarTexture = p.avatar;
                            avatars.push_back(a);
                        }

                        gamePanel->setAvatars(avatars, localId);
                    } else {
                        std::cerr << "MessageHandler: game panel exists but has wrong type" << std::endl;
                    }
                }
            } else {
                std::cerr << "MessageHandler: BROADCASTPLAYERS has invalid payload structure" << std::endl;
            }
        }

        else if(msg.type == rummikub::common::MessageType::BROADCASTGAMESTART) {
            std::cout << "MessageHandler: received BROADCASTGAMESTART from " << msg.sender << std::endl;

            Panel* panel = clientApp->getUiController()->getPanel("game");

            if (panel) {
                auto* gamePanel = dynamic_cast<GamePanel*>(panel);
                if (gamePanel) {
                    if (msg.payload.contains("playerOrder") && msg.payload["playerOrder"].is_array()) {
                        std::vector<GamePanel::AvatarInfo> avatars;
                        int localId = clientApp->getLocalId();

                        for (const auto& currP : msg.payload["playerOrder"]) {
                            GamePanel::AvatarInfo a;
                            a.id = currP.value("playerId", -1);
                            a.username = currP.value("playerName", std::string("Player"));
                            a.rackCount = 0;
                            a.avatarTexture = currP.value("avatar", std::string(""));
                            avatars.push_back(a);
                        }

                        gamePanel->setAvatars(avatars, localId);
                    }
                } else {
                    std::cerr << "MessageHandler: game panel exists but has wrong type" << std::endl;
                }
            } else {
                std::cerr << "MessageHandler: game panel not found" << std::endl;
            }

            auto* ui = clientApp->getUiController();

            if (!ui->inGame) {
                clientApp->getUiController()->switchToPanel("game");
            }
        }

        else if(msg.type == rummikub::common::MessageType::BROADCASTGAMESTATE) {
            std::cout << "MessageHandler: received BROADCASTGAMESTATE from " << msg.sender << std::endl;

            Panel* panel = clientApp->getUiController()->getPanel("game");

            if (panel) {
                auto* gamePanel = dynamic_cast<GamePanel*>(panel);
                if (gamePanel) {
                    if (msg.payload.contains("gameState") && msg.payload["gameState"].is_object()) {
                        const auto& gs = msg.payload["gameState"];
                        //std::cout << "Current GameState: " << gs.dump() << std::endl;

                        if (gs.contains("currentPlayerId")) {
                            int currpid = gs["currentPlayerId"].get<int>();
                            gamePanel->setCurrentPlayerTurn(currpid);
                            std::cout << "current player id set to " << currpid << std::endl;
                        }

                        if (gs.contains("turnNumber")) {
                            int turnNumber = gs["turnNumber"].get<int>();
                            gamePanel->setCurrentTurn(turnNumber + 1);
                        }

                        if (gs.contains("timerEnds")) {
                            float remaining = static_cast<float>(gs["timerEnds"].get<int>());
                            gamePanel->setTimerRemaining(remaining);
                        }

                        if (gs.contains("players") && gs["players"].is_array()) {
                            std::vector<GamePanel::AvatarInfo> avatars;
                            int localId = clientApp->getLocalId();

                            for (const auto& pj : gs["players"]) {
                                GamePanel::AvatarInfo a;
                                a.id = pj.value("playerId", -1);
                                a.username = pj.value("playerName", std::string("Player"));
                                a.avatarTexture = pj.value("avatar", std::string(""));
                                a.rackCount = 0;
                                avatars.push_back(a);
                            }

                            gamePanel->setAvatars(avatars, localId);
                        }

                        if (gs.contains("rackCounts") && gs["rackCounts"].is_array()) {
                            std::vector<std::pair<int, int>> rackCounts;

                            for (const auto& rcJson : gs["rackCounts"]) {
                                int pid   = rcJson.value("playerId", -1);
                                int count = rcJson.value("rackCount", 0);
                                if (pid >= 0) rackCounts.emplace_back(pid, count);
                            }
                            gamePanel->updateAvatarRackCounts(rackCounts);
                        }

                        if (gs.contains("tableSets") && gs["tableSets"].is_array()) {
                            std::vector<rummikub::common::TableSet> newTable;
                            newTable.reserve(gs["tableSets"].size());

                            for (const auto& setJson : gs["tableSets"]) {
                                newTable.push_back(setJson.get<rummikub::common::TableSet>());
                            }

                            gamePanel->setTableState(newTable);
                        }

                        if (gs.contains("firstMeldDone") && gs["firstMeldDone"].is_array()) {
                            int localId = clientApp->getLocalId();
                            bool done = false;

                            for (const auto& e : gs["firstMeldDone"]) {
                                if (e.value("playerId", -1) == localId) {
                                    done = e.value("done", false);
                                    break;
                                }
                            }

                            gamePanel->setInitialMeldDone(done);
                        }
                    }
                } else {
                    std::cerr << "MessageHandler: game panel exists but has wrong type" << std::endl;
                }
            } else {
                std::cerr << "MessageHandler: game panel not found" << std::endl;
            }
        }

        else if(msg.type == rummikub::common::MessageType::BROADCASTPRIVATESTATE) {
            std::cout << "MessageHandler: received BROADCASTPRIVATESTATE from " << msg.sender << std::endl;

            Panel* panel = clientApp->getUiController()->getPanel("game");

            if (panel) {
                auto* gamePanel = dynamic_cast<GamePanel*>(panel);
                if (gamePanel) {
                    if (msg.payload.contains("tiles") && msg.payload["tiles"].is_array()) {
                        std::vector<rummikub::common::Tile> tiles;
                        tiles.reserve(msg.payload["tiles"].size());

                        for (const auto& currT : msg.payload["tiles"]) {
                            std::cout << currT << std::endl;
                            rummikub::common::Tile tile;
                            from_json(currT, tile);
                            tiles.push_back(tile);
                        }

                        gamePanel->setRackFromTiles(tiles);
                    }
                } else {
                    std::cerr << "MessageHandler: game panel exists but has wrong type" << std::endl;
                }
            } else {
                std::cerr << "MessageHandler: game panel not found" << std::endl;
            }
        }

        else if (msg.type == rummikub::common::MessageType::BROADCASTENDROUND) {
            std::cout << "MessageHandler: received BROADCASTENDROUND from " << msg.sender << std::endl;

            std::string lobbyId = msg.payload.value("lobbyId", std::string(""));
            int winnerId = msg.payload.value("winnerId", -1);
            std::string winnerName = msg.payload.value("winnerName", std::string("Player"));
            int roundNumber = msg.payload.value("roundNumber", 0);

            Panel* panel = clientApp->getUiController()->getPanel("lobby");
            if (panel) {
                if (auto* lobbyPanel = dynamic_cast<LobbyPanel*>(panel)) {
                    lobbyPanel->onRoundEnded(roundNumber);
                }
            }

            clientApp->getUiController()->setNotificationColor(sf::Color::Magenta);
            clientApp->getUiController()->displayNotification(winnerName + " won round " + std::to_string(roundNumber) + "!");
            clientApp->getUiController()->switchToPanel("lobby");
        }

        else if (msg.type == rummikub::common::MessageType::BROADCASTENDOFGAME) {
            std::cout << "MessageHandler: received BROADCASTENDOFGAME from " << msg.sender << std::endl;

            std::string lobbyId = msg.payload.value("lobbyId", std::string(""));
            int winnerId = msg.payload.value("winnerId", -1);
            std::string winnerName = msg.payload.value("winnerName", std::string("Player"));

            Panel* panel = clientApp->getUiController()->getPanel("lobby");
            if (panel) {
                if (auto* lobbyPanel = dynamic_cast<LobbyPanel*>(panel)) {
                    lobbyPanel->onGameEnded();
                }
            }

            clientApp->getUiController()->setNotificationColor(sf::Color::Magenta);
            clientApp->getUiController()->displayNotification("Game finished! Congratulations to " + winnerName + "!");
        }

        // the following besides chat message can be implemented through server message and game state
        else if(msg.type == rummikub::common::MessageType::BROADCASTTABLESTATE) {
            std::cout << "MessageHandler: received BROADCASTTABLESTATE from " << msg.sender << std::endl;
            // TODO handle broadcast table state
        }
        else if(msg.type == rummikub::common::MessageType::BROADCASTVALIDATION) {
            std::cout << "MessageHandler: received BROADCASTVALIDATION from " << msg.sender << std::endl;

            bool valid = msg.payload.value("isValid", false);

            Panel* panel = clientApp->getUiController()->getPanel("game");

            if (panel) {
                auto* gamePanel = dynamic_cast<GamePanel*>(panel);
                if (gamePanel) {
                    gamePanel->triggerTableFlash(valid);
                } else {
                    std::cerr << "MessageHandler: game panel exists but has wrong type" << std::endl;
                }
            } else {
                std::cerr << "MessageHandler: game panel not found" << std::endl;
            }
        }

        else if(msg.type == rummikub::common::MessageType::BROADCASTNEWTILE) {
            std::cout << "MessageHandler: received BROADCASTNEWTILE from " << msg.sender << std::endl;
            // TODO handle broadcast new tile
        }
        else if(msg.type == rummikub::common::MessageType::BROADCASTNEWTURN) {
            std::cout << "MessageHandler: received BROADCASTNEWTURN from " << msg.sender << std::endl;
            // TODO handle broadcast new turn
        }
        else if (msg.type == rummikub::common::MessageType::BROADCASTCHATMESSAGE) {
            std::cout << "MessageHandler: received BROADCASTCHATMESSAGE from " << msg.sender << std::endl;


            std::string from = msg.payload["from"].get<std::string>();
            std::string text = msg.payload["text"].get<std::string>();

            auto& ui = *clientApp->getUiController();
            ui.getChatOverlay().appendMessage(from, text, false);
        }

        else if (msg.type == rummikub::common::MessageType::SERVERMESSAGE) {
            std::cout << "MessageHandler: received SERVERMESSAGE from " << msg.sender << std::endl;

            std::string text = msg.payload["text"].get<std::string>();

            clientApp->getUiController()->setNotificationColor(sf::Color::Red);
            clientApp->getUiController()->displayNotification(text);
        }

        else if (msg.type == rummikub::common::MessageType::SERVERDISCONNECTED) {
            std::cout << "MessageHandler: received SERVERDISCONNECTED from " << msg.sender << std::endl;

            auto* ui = clientApp->getUiController();

            ui->setNotificationColor(sf::Color::Red);
            ui->displayNotification("Connection to server lost");

            ui->switchToPanel("title");
        }

        else if (msg.type == rummikub::common::MessageType::BROADCASTPAUSEGAME) {
            std::cout << "MessageHandler: received BROADCASTPAUSEGAME from " << msg.sender << std::endl;

            int timeout = msg.payload.value("timeout", 30);

            Panel* panel = clientApp->getUiController()->getPanel("game");

            if (auto* gamePanel = dynamic_cast<GamePanel*>(panel)) {
                gamePanel->setServerPausedGame(true);
                gamePanel->setServerPauseCountdown(static_cast<float>(timeout));
            }


            //clientApp->getUiController()->setNotificationColor(sf::Color::Yellow);
            //clientApp->getUiController()->displayNotification("Game paused: waiting for a player to reconnect...");
        }

        else if (msg.type == rummikub::common::MessageType::BROADCASTRESUMEGAME) {
            std::cout << "MessageHandler: received BROADCASTRESUMEGAME from " << msg.sender << std::endl;

            Panel* panel = clientApp->getUiController()->getPanel("game");

            if (auto* gamePanel = dynamic_cast<GamePanel*>(panel)) {
                gamePanel->setServerPausedGame(false);
                gamePanel->setServerPauseCountdown(0.f);
            }

            clientApp->getUiController()->setNotificationColor(sf::Color::Green);
            clientApp->getUiController()->displayNotification("Game resumed");
        }

        else if (msg.type == rummikub::common::MessageType::BROADCASTDISCONNECT) {
            std::cout << "MessageHandler: received BROADCASTDISCONNECT from " << msg.sender << std::endl;

            int pid = msg.payload.value("playerId", -1);
            int timeout = msg.payload.value("timeout", 30);

            //clientApp->getUiController()->setNotificationColor(sf::Color::Yellow);
            //clientApp->getUiController()->displayNotification("Player " + std::to_string(pid) + " disconnected. Waiting " + std::to_string(timeout) + "s for reconnect.");
        }

        else if (msg.type == rummikub::common::MessageType::SUCCESSFULRECONNECT) {
            std::cout << "MessageHandler: received SUCCESSFULRECONNECT\n";

            const auto& pl = msg.payload;

            if (pl.contains("pId")) {
                clientApp->setLocalId(pl["pId"].get<int>());
            }

            clientApp->setLocalLobbyId(pl.value("lobbyId", std::string("")));
            clientApp->setLocalLobbyName(pl.value("lobbyName", std::string("")));

            if (pl.contains("settings") && pl["settings"].is_object()) {
                const auto& s = pl["settings"];
                int rounds = s.value("settingsRound", 3);
                int timer  = s.value("settingsTimer", 60);
                bool extreme = s.value("settingsExtreme", false);

                if (auto* lobbyPanel = dynamic_cast<LobbyPanel*>(clientApp->getUiController()->getPanel("lobby"))) {
                    lobbyPanel->onSettingsUpdate(rounds, timer, extreme);
                }
            }

            if (pl.contains("players") && pl["players"].is_array()) {
                std::vector<rummikub::common::PlayerInfo> players;
                int hostId = -1;

                for (const auto& pj : pl["players"]) {
                    rummikub::common::PlayerInfo pi;
                    pi.id          = pj.value("playerId", -1);
                    pi.name        = pj.value("playerName", "Unknown");
                    pi.isHost      = pj.value("isHost", false);
                    pi.isReady     = pj.value("isReady", false);
                    pi.isConnected = pj.value("isConnected", true);
                    pi.isAI        = pj.value("isAI", false);
                    pi.avatar      = pj.value("avatar", std::string(""));
                    if (pi.isHost) hostId = pi.id;
                    players.push_back(pi);
                }

                if (auto* lobbyPanel = dynamic_cast<LobbyPanel*>(clientApp->getUiController()->getPanel("lobby"))) {
                    lobbyPanel->onPlayerListUpdate(players, hostId);
                }

                if (auto* gamePanel = dynamic_cast<GamePanel*>(clientApp->getUiController()->getPanel("game"))) {
                    std::vector<GamePanel::AvatarInfo> avatars;
                    int localId = clientApp->getLocalId();
                    for (const auto& p : players) {
                        GamePanel::AvatarInfo a;
                        a.id = p.id;
                        a.username = p.name;
                        a.rackCount = 0;
                        a.avatarTexture = p.avatar;
                        avatars.push_back(a);
                    }
                    gamePanel->setAvatars(avatars, localId);
                }
            }

            const bool inGame = pl.value("inGame", false);

            if (inGame) {
                if (auto* gamePanel = dynamic_cast<GamePanel*>(clientApp->getUiController()->getPanel("game"))) {

                    if (pl.contains("gameState") && pl["gameState"].is_object()) {
                        const auto& gs = pl["gameState"];

                        if (gs.contains("currentPlayerId")) gamePanel->setCurrentPlayerTurn(gs["currentPlayerId"].get<int>());
                        if (gs.contains("turnNumber"))      gamePanel->setCurrentTurn(gs["turnNumber"].get<int>() + 1);
                        if (gs.contains("timerEnds"))       gamePanel->setTimerRemaining((float)gs["timerEnds"].get<int>());

                        if (gs.contains("rackCounts") && gs["rackCounts"].is_array()) {
                            std::vector<std::pair<int,int>> rackCounts;
                            for (const auto& rc : gs["rackCounts"]) {
                                rackCounts.emplace_back(rc.value("playerId", -1), rc.value("rackCount", 0));
                            }
                            gamePanel->updateAvatarRackCounts(rackCounts);
                        }

                        if (gs.contains("tableSets") && gs["tableSets"].is_array()) {
                            std::vector<rummikub::common::TableSet> newTable;
                            for (const auto& setJson : gs["tableSets"]) {
                                newTable.push_back(setJson.get<rummikub::common::TableSet>());
                            }
                            gamePanel->setTableState(newTable);
                        }

                        if (gs.contains("firstMeldDone") && gs["firstMeldDone"].is_array()) {
                            int localId = clientApp->getLocalId();
                            bool done = false;

                            for (const auto& e : gs["firstMeldDone"]) {
                                if (e.value("playerId", -1) == localId) {
                                    done = e.value("done", false);
                                    break;
                                }
                            }

                            gamePanel->setInitialMeldDone(done);
                        }
                    }

                    if (pl.contains("privateState") && pl["privateState"].is_object()) {
                        const auto& ps = pl["privateState"];
                        if (ps.contains("tiles") && ps["tiles"].is_array()) {
                            std::vector<rummikub::common::Tile> tiles;
                            for (const auto& tj : ps["tiles"]) {
                                rummikub::common::Tile t;
                                from_json(tj, t);
                                tiles.push_back(t);
                            }
                            gamePanel->setRackFromTiles(tiles);
                        }
                    }
                }
            }

            std::string target = pl.value("targetPanel", inGame ? "game" : "lobby");
            clientApp->getUiController()->switchToPanel(target);
        }

        // Unknown message type
        else {
            std::cout << "MessageHandler: received unknown message type " << msg.type << " from " << msg.sender << std::endl;
        }
        localQ.pop();
    }
}

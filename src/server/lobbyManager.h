#pragma once
#include <map>
#include "lobby.h"

class Lobby;

//Unsure about mapping lobbyid to lobby

class LobbyManager{
    public:
        LobbyManager(lobbies, int nextLobbyIdCounter); // constructor
        ~LobbyManager(); // destructor

        void createLobby(int hostPlayerId, std::string hostPlayerName, std::string lobbyName, std::string lobbyPassword);
        void closeLobby(std::string);
        getLobby(std::string lobbyId);
        void broadcastLobbyList(int playerId);


    private:
        std::map<std::string, Lobby> lobbies;
        int nextLobbyIdCounter;
}

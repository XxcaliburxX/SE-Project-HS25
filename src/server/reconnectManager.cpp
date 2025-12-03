#include "server/reconnectManager.h"
/**
* @file reconnectManager.cpp
* @brief Implementation of the ReconnectManager class for handling player reconnections.
* This class manages player reconnections by tracking pending reconnects with deadlines
* and lobby associations. It provides methods to register disconnections, apply reconnections,
* and handle missed reconnections.
*/

/**
* @brief Constructor for ReconnectManager.
* @param pendingReconnects A map of player IDs to their reconnect deadlines and lobby IDs.
* @param reconnectTimeoutMs The timeout duration for reconnections in milliseconds.
* This constructor initializes the ReconnectManager with the provided pending reconnects
* and timeout duration.
*/
ReconnectManager::ReconnectManager(std::map<int, std::pair<long, std::string>> pendingReconnects, long reconnectTimeoutMs)
    : pendingReconnects(std::move(pendingReconnects)), reconnectTimeoutMs(reconnectTimeoutMs) {}

/// @brief Destructor
ReconnectManager::~ReconnectManager() = default;
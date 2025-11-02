#include "server/reconnectManager.h"
//constructor
ReconnectManager::ReconnectManager(std::map<int, std::pair<long, std::string>> pendingReconnects, long reconnectTimeoutMs)
    : pendingReconnects(std::move(pendingReconnects)), reconnectTimeoutMs(reconnectTimeoutMs) {}
//destructor
ReconnectManager::~ReconnectManager() = default;
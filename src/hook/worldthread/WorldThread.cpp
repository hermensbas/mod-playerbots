/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "WorldThread.h"
#include "Log.h"
#include <exception>
#include <mutex>
#include <utility>
#include <vector>

namespace
{
std::mutex workLock;
std::vector<std::function<void()>> pendingWork;
thread_local bool isWorldThread = false;
}  // namespace

bool WorldThread::IsCurrent()
{
    return isWorldThread;
}

void WorldThread::Add(std::function<void()> work)
{
    std::lock_guard<std::mutex> const guard(workLock);
    pendingWork.push_back(std::move(work));
}

void WorldThread::Update()
{
    isWorldThread = true;

    // Work can add new work. That waits for the next update.
    std::vector<std::function<void()>> work;
    {
        std::lock_guard<std::mutex> const guard(workLock);
        work.swap(pendingWork);
    }

    for (std::function<void()> const& function : work)
    {
        // An error that nobody catches stops the server.
        try
        {
            function();
        }
        catch (std::exception const& error)
        {
            LOG_ERROR("playerbots", "Error in the work of a bot for the world thread: {}", error.what());
        }
    }
}

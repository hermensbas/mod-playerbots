/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_WORLDTHREAD_H
#define PLAYERBOTS_WORLDTHREAD_H

#include <functional>

/**
 * Work that a bot may not do in the thread of its map (cmangos: the messager of the world).
 *
 * The maps update at the same time, each in its own thread, and a bot thinks in the update of its map. What it shares
 * with players on other maps may change only in the world thread, while no map updates: groups, guilds, arena teams,
 * the queues of the battlegrounds, instance saves, and the login and logout of bots.
 *
 * Actions use PlayerbotAI::RunInWorldThread and RunActionInWorldThread. A packet that only needs the right thread goes
 * through the queue of the session (WorldSession::QueuePacket).
 */
namespace WorldThread
{
/// Whether the caller runs in the world thread.
bool IsCurrent();

/// From any thread. The work runs at the end of this update of the world, or in the next one. It must find players
/// again by their GUID.
void Add(std::function<void()> work);

/// Only for the update of the world: marks its thread, and does the work.
void Update();
}  // namespace WorldThread

#endif

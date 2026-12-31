/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_PLAYERBOTCOMMANDSERVER_H
#define PLAYERBOTS_PLAYERBOTCOMMANDSERVER_H

/// A port on the server through which another program can send commands to bots.
class PlayerbotCommandServer
{
public:
    /// The only one, for the whole server.
    static PlayerbotCommandServer& instance()
    {
        static PlayerbotCommandServer instance;

        return instance;
    }

    /// Starts the command server in its own thread.
    void Start();

private:
    /// Begins empty.
    PlayerbotCommandServer() = default;
    /// Nothing to clean up.
    ~PlayerbotCommandServer() = default;

    /// It cannot be copied.
    PlayerbotCommandServer(PlayerbotCommandServer const&) = delete;
    /// It cannot be assigned.
    PlayerbotCommandServer& operator=(PlayerbotCommandServer const&) = delete;

    /// It cannot be moved.
    PlayerbotCommandServer(PlayerbotCommandServer&&) = delete;
    /// It cannot be moved.
    PlayerbotCommandServer& operator=(PlayerbotCommandServer&&) = delete;
};

#endif

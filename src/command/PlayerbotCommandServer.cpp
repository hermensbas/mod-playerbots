/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "PlayerbotCommandServer.h"
#include "IoContext.h"
#include "RandomPlayerbotMgr.h"
#include "WorldThread.h"
#include <boost/asio.hpp>
#include <boost/bind.hpp>
#include <boost/smart_ptr.hpp>
#include <boost/thread/thread.hpp>
#include <chrono>
#include <cstdlib>
#include <future>
#include <memory>
#include <string>

using boost::asio::ip::tcp;
typedef boost::shared_ptr<tcp::socket> socket_ptr;

/// Reads one line from the connection. False when the other side is gone, or sends a line without end.
bool ReadLine(socket_ptr sock, std::string* buffer, std::string* line)
{
    // Do the real reading from fd until buffer has '\n'.
    std::string::iterator pos;
    while ((pos = find(buffer->begin(), buffer->end(), '\n')) == buffer->end())
    {
        constexpr size_t MAX_LINE = 4096;
        if (buffer->size() > MAX_LINE)
        {
            return false;
        }

        char buf[1025];
        boost::system::error_code error;
        size_t n = sock->read_some(boost::asio::buffer(buf, sizeof(buf) - 1), error);  // one byte for the end
        if (n == static_cast<size_t>(-1) || error == boost::asio::error::eof)
        {
            return false;
        }
        else if (error)
        {
            throw boost::system::system_error(error);  // Some other error.
        }

        buf[n] = 0;
        *buffer += buf;
    }

    *line = std::string(buffer->begin(), pos);
    *buffer = std::string(pos + 1, buffer->end());
    return true;
}

/// The maps and the logins change the bots all the time, so only the world thread can look for one.
std::string Ask(std::string const& request)
{
    auto const answer = std::make_shared<std::promise<std::string>>();
    std::future<std::string> result = answer->get_future();
    WorldThread::Add([answer, request]()
                     { answer->set_value(RandomPlayerbotMgr::instance().HandleRemoteCommand(request)); });

    constexpr std::chrono::seconds MAX_WAIT(10);
    return result.wait_for(MAX_WAIT) == std::future_status::ready ? result.get() : "no answer";
}

/// Answers one connection: each line is a request, until the other side is gone.
void session(socket_ptr sock)
{
    try
    {
        std::string buffer, request;
        while (ReadLine(sock, &buffer, &request))
        {
            std::string const response = Ask(request) + "\n";
            boost::asio::write(*sock, boost::asio::buffer(response.c_str(), response.size()));
            request = "";
        }
    }
    catch (std::exception& e)
    {
        LOG_ERROR("playerbots", "{}", e.what());
    }
}

/// Waits for connections from this computer, and gives each one its own thread.
void server(Acore::Asio::IoContext& io_service, short port)
{
    // There is no password, so only programs on this computer can connect.
    tcp::acceptor a(io_service, tcp::endpoint(boost::asio::ip::address_v4::loopback(), port));
    for (;;)
    {
        socket_ptr sock(new tcp::socket(io_service));
        a.accept(*sock);
        boost::thread t(boost::bind(session, sock));
    }
}

/// The thread of the command server. Without a port in the settings it ends at once.
void Run()
{
    if (!sPlayerbotAIConfig.CommandServerPort)
    {
        return;
    }

    std::ostringstream s;
    s << "Starting Playerbots Command Server on port " << sPlayerbotAIConfig.CommandServerPort;
    LOG_INFO("playerbots", "{}", s.str().c_str());

    try
    {
        Acore::Asio::IoContext io_service;
        server(io_service, sPlayerbotAIConfig.CommandServerPort);
    }

    catch (std::exception& e)
    {
        LOG_ERROR("playerbots", "{}", e.what());
    }
}

void PlayerbotCommandServer::Start()
{
    std::thread serverThread(Run);
    serverThread.detach();
}

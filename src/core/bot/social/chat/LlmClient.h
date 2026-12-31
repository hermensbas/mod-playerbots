/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_LLMCLIENT_H
#define PLAYERBOTS_LLMCLIENT_H

#include <future>
#include <memory>
#include <string>
#include <vector>

#include "LlmText.h"

/// What goes to the server for AI chat, and how to read its answer.
struct LlmQuestion
{
    std::string json;
    LlmPatterns patterns;
};

/// What came back from the server for AI chat.
struct LlmAnswer
{
    std::vector<std::string> messages;
    // What the server sent, or why there is no answer.
    std::string raw;
};

/**
 * Asks a language model over HTTP or HTTPS.
 *
 * All requests run in one thread of their own, that never waits for a single one. It only knows texts, so a bot can log
 * out while the model still thinks: then nobody takes the answer.
 */
class LlmClient
{
public:
    /// The only one, for the whole server.
    static LlmClient& instance();

    /// From any thread. With get() the answer throws std::future_error when the server stops before it comes.
    std::future<LlmAnswer> Ask(LlmQuestion question);
    /// Drops all requests. After it there are no answers any more.
    void Stop();

private:
    class Worker;

    /// Makes the worker, without a thread yet.
    LlmClient();
    /// Nothing to clean up.
    ~LlmClient();

    std::unique_ptr<Worker> _worker;
};

#endif

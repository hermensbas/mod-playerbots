/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "LlmClient.h"

#include <atomic>
#include <chrono>
#include <mutex>
#include <optional>
#include <thread>
#include <utility>

#include <boost/asio/executor_work_guard.hpp>
#include <boost/asio/io_context.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/post.hpp>
#include <boost/asio/ssl/context.hpp>
#include <boost/asio/ssl/host_name_verification.hpp>
#include <boost/asio/ssl/stream.hpp>
#include <boost/beast/core/flat_buffer.hpp>
#include <boost/beast/core/tcp_stream.hpp>
#include <boost/beast/http.hpp>

#include "Log.h"
#include "PlayerbotAIConfig.h"

namespace
{
namespace asio = boost::asio;
namespace beast = boost::beast;
namespace http = boost::beast::http;
using Error = boost::system::error_code;

/// One question. It lives as long as something waits for it, and gives its answer or none.
class Request : public std::enable_shared_from_this<Request>
{
public:
    /// `answer`: gets the answer. `running`: counts the questions that go on.
    Request(asio::io_context& context, asio::ssl::context& ssl, LlmSettings const& settings, LlmQuestion question,
            std::promise<LlmAnswer> answer, std::atomic<uint32>& running)
        : _endpoint(*settings.endpoint),
          _verifyCertificate(settings.verifyCertificate),
          _timeout(settings.timeout),
          _patterns(std::move(question.patterns)),
          _answer(std::move(answer)),
          _running(running),
          _resolver(context),
          _stream(context, ssl)
    {
        ++_running;
        _parser.body_limit(MAX_ANSWER_SIZE);

        _request.method(http::verb::post);
        _request.target(_endpoint.path);
        _request.version(11);
        _request.set(http::field::host, _endpoint.host);
        _request.set(http::field::content_type, "application/json");
        _request.set(http::field::accept, "application/json");
        _request.set(http::field::connection, "close");
        if (!settings.apiKey.empty())
        {
            _request.set(http::field::authorization, "Bearer " + settings.apiKey);
        }

        _request.body() = std::move(question.json);
        _request.prepare_payload();
    }

    /// One question less goes on.
    ~Request() { --_running; }

    /// It cannot be copied.
    Request(Request const&) = delete;
    /// It cannot be assigned.
    Request& operator=(Request const&) = delete;

    /// Looks up the address of the service.
    void Start()
    {
        _resolver.async_resolve(
            _endpoint.host, _endpoint.port,
            [self = shared_from_this()](Error error, asio::ip::tcp::resolver::results_type const& addresses)
            {
                if (!self->HasFailed(error, "no address"))
                {
                    self->Connect(addresses);
                }
            });
    }

private:
    static constexpr std::size_t MAX_ANSWER_SIZE = 256 * 1024;

    /// Connects to the service.
    void Connect(asio::ip::tcp::resolver::results_type const& addresses)
    {
        // For everything that comes now.
        _stream.next_layer().expires_after(std::chrono::seconds(_timeout));
        _stream.next_layer().async_connect(
            addresses,
            [self = shared_from_this()](Error error, asio::ip::tcp::endpoint const& /*address*/)
            {
                if (self->HasFailed(error, "no connection"))
                {
                    return;
                }

                if (self->_endpoint.isHttps)
                {
                    self->Handshake();
                }
                else
                {
                    self->Send(self->_stream.next_layer());
                }
            });
    }

    /// Begins a safe connection, for https.
    void Handshake()
    {
        // The server can have more than one name.
        SSL_set_tlsext_host_name(_stream.native_handle(), _endpoint.host.c_str());
        _stream.set_verify_mode(_verifyCertificate ? asio::ssl::verify_peer : asio::ssl::verify_none);
        if (_verifyCertificate)
        {
            _stream.set_verify_callback(asio::ssl::host_name_verification(_endpoint.host));
        }

        _stream.async_handshake(asio::ssl::stream_base::client,
                                [self = shared_from_this()](Error error)
                                {
                                    if (!self->HasFailed(error, "no safe connection"))
                                    {
                                        self->Send(self->_stream);
                                    }
                                });
    }

    /// Sends the question.
    template <class Stream>
    void Send(Stream& stream)
    {
        http::async_write(stream, _request,
                          [self = shared_from_this(), &stream](Error error, std::size_t /*size*/)
                          {
                              if (!self->HasFailed(error, "the question was not sent"))
                              {
                                  self->Receive(stream);
                              }
                          });
    }

    /// Waits for the answer.
    template <class Stream>
    void Receive(Stream& stream)
    {
        http::async_read(stream, _buffer, _parser,
                         [self = shared_from_this()](Error error, std::size_t /*size*/)
                         {
                             if (!self->HasFailed(error, "no answer"))
                             {
                                 self->Finish();
                             }
                         });
    }

    /// Reads the answer and gives it to the bot.
    void Finish()
    {
        LlmAnswer answer;
        answer.raw = _parser.get().body();
        if (http::to_status_class(_parser.get().result()) != http::status_class::successful)
        {
            answer.raw = std::to_string(_parser.get().result_int()) + ": " + answer.raw;
            LOG_ERROR("playerbots", "Playerbots.LLM: the server refuses the question: {}", answer.raw.substr(0, 500));
        }
        else
        {
            answer.messages = LlmText::GetMessages(answer.raw, _patterns);
        }

        _answer.set_value(std::move(answer));
    }

    /// Gives no answer when something went wrong.
    /// @return true when it did
    bool HasFailed(Error error, char const* what)
    {
        if (!error)
        {
            return false;
        }

        LlmAnswer answer;
        answer.raw = std::string(what) + ": " + error.message();
        LOG_ERROR("playerbots", "Playerbots.LLM: {}:{}, {}", _endpoint.host, _endpoint.port, answer.raw);
        _answer.set_value(std::move(answer));
        return true;
    }

    LlmEndpoint const _endpoint;
    bool const _verifyCertificate;
    uint32 const _timeout;
    LlmPatterns const _patterns;
    std::promise<LlmAnswer> _answer;
    std::atomic<uint32>& _running;

    asio::ip::tcp::resolver _resolver;
    asio::ssl::stream<beast::tcp_stream> _stream;
    beast::flat_buffer _buffer;
    http::request<http::string_body> _request;
    http::response_parser<http::string_body> _parser;
};

/// An answer without a text.
std::future<LlmAnswer> GiveNoAnswer(std::promise<LlmAnswer> answer, std::string const& reason)
{
    answer.set_value(LlmAnswer{{}, reason});
    return answer.get_future();
}
}  // namespace

/// One thread that sends the questions to the server for AI chat, and waits for the answers.
class LlmClient::Worker
{
public:
    /// Stops the thread.
    ~Worker() { Stop(); }

    /// Sends a question. The answer comes later.
    std::future<LlmAnswer> Ask(LlmQuestion question)
    {
        LlmSettings const& settings = sPlayerbotAIConfig.Llm;
        std::promise<LlmAnswer> promise;
        if (!settings.endpoint)
        {
            return GiveNoAnswer(std::move(promise), "Playerbots.LLM.ApiEndpoint is wrong");
        }

        std::lock_guard<std::mutex> const guard(_lock);
        if (_isStopped)
        {
            return GiveNoAnswer(std::move(promise), "the server stops");
        }

        if (_running >= settings.maxRequests)
        {
            return GiveNoAnswer(std::move(promise), "too many questions at the same time");
        }

        if (!_thread.joinable())
        {
            Error error;
            _ssl.set_default_verify_paths(error);
            _thread = std::thread(&Worker::Run, this);
        }

        std::future<LlmAnswer> answer = promise.get_future();
        auto request =
            std::make_shared<Request>(_context, _ssl, settings, std::move(question), std::move(promise), _running);
        asio::post(_context, [request] { request->Start(); });
        return answer;
    }

    /// Stops the thread, and all questions with it.
    void Stop()
    {
        {
            std::lock_guard<std::mutex> const guard(_lock);
            _isStopped = true;
        }

        _context.stop();
        if (_thread.joinable())
        {
            _thread.join();
        }
    }

private:
    /// Works off the questions until somebody stops it.
    void Run()
    {
        while (!_context.stopped())
        {
            // A wrong pattern, or a server that does not speak HTTP. Only this request ends.
            try
            {
                _context.run();
            }
            catch (std::exception const& error)
            {
                LOG_ERROR("playerbots", "Playerbots.LLM: {}", error.what());
            }
        }
    }

    std::mutex _lock;
    bool _isStopped{false};
    std::atomic<uint32> _running{0};  // the requests, also those that end with the context
    asio::ssl::context _ssl{asio::ssl::context::tls_client};
    asio::io_context _context{1};
    /// Keeps the thread alive while there is no question.
    asio::executor_work_guard<asio::io_context::executor_type> _work{asio::make_work_guard(_context)};
    std::thread _thread;
};

LlmClient::LlmClient() : _worker(std::make_unique<Worker>()) {}

LlmClient::~LlmClient() = default;

LlmClient& LlmClient::instance()
{
    static LlmClient instance;
    return instance;
}

std::future<LlmAnswer> LlmClient::Ask(LlmQuestion question)
{
    return _worker->Ask(std::move(question));
}

void LlmClient::Stop()
{
    _worker->Stop();
}

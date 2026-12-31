/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_LLMTEXT_H
#define PLAYERBOTS_LLMTEXT_H

#include <cstddef>
#include <map>
#include <string>
#include <vector>

/// Regular expressions that find the words of the model in what the server sends. An empty one does nothing.
struct LlmPatterns
{
    std::string start;   // the answer starts after it
    std::string end;     // and ends before it
    std::string remove;  // not in a message
    std::string split;   // one message
};

/// Texts to and from a language model (from cmangos, PlayerbotLLMInterface).
namespace LlmText
{
// "<bot name>" and what comes in its place.
using Placeholders = std::map<std::string, std::string>;

/// Puts the values in place of their names, such as "<bot name>".
std::string Fill(std::string text, Placeholders const& placeholders);
/// The values, so that they fit into JSON.
Placeholders EscapeForJson(Placeholders placeholders);
/// The names of creatures can have characters with a meaning in a pattern.
LlmPatterns Fill(LlmPatterns patterns, Placeholders placeholders);

/// Forgets the oldest words, so that "length", the size of the whole question, is not more than "maxLength".
void LimitContext(std::string& context, std::size_t length, std::size_t maxLength);

/// The messages in the answer of the server. Throws std::regex_error for a wrong pattern.
std::vector<std::string> GetMessages(std::string const& answer, LlmPatterns const& patterns);

/// Parts that a client can show, without an end in the middle of a word.
std::vector<std::string> SplitLongMessage(std::string const& message, std::size_t maxLength);
}  // namespace LlmText

#endif

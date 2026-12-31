/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "LlmText.h"

#include <algorithm>
#include <charconv>
#include <cstdint>
#include <optional>
#include <regex>
#include <string_view>

#include "PlayerbotTextMgr.h"

namespace
{
std::string EscapeForJson(std::string const& text)
{
    std::string escaped;
    escaped.reserve(text.size());
    for (char const c : text)
    {
        switch (c)
        {
            case '"':
                escaped += "\\\"";
                break;
            case '\\':
                escaped += "\\\\";
                break;
            case '\n':
                escaped += "\\n";
                break;
            default:
                escaped += static_cast<unsigned char>(c) < 0x20 ? ' ' : c;
                break;
        }
    }

    return escaped;
}

/// The text, so that each letter in a pattern means only itself.
std::string EscapeForRegex(std::string const& text)
{
    std::string escaped;
    for (char const c : text)
    {
        if (std::string_view(R"(\^$.|?*+()[]{})").find(c) != std::string_view::npos)
        {
            escaped += '\\';
        }

        escaped += c;
    }

    return escaped;
}

/// Adds one letter by its number.
void AppendUtf8(std::string& text, uint32_t codePoint)
{
    if (codePoint < 0x80)
    {
        text += char(codePoint);
    }
    else if (codePoint < 0x800)
    {
        text += char(0xC0 | (codePoint >> 6));
        text += char(0x80 | (codePoint & 0x3F));
    }
    else
    {
        text += char(0xE0 | (codePoint >> 12));
        text += char(0x80 | ((codePoint >> 6) & 0x3F));
        text += char(0x80 | (codePoint & 0x3F));
    }
}

/// The number in "\u2019", when the text has one at this place.
std::optional<uint32_t> GetUnicodeEscape(std::string const& text, std::size_t start)
{
    constexpr std::size_t LENGTH = 6;
    if (start + LENGTH > text.size() || text[start] != '\\' || text[start + 1] != 'u')
    {
        return std::nullopt;
    }

    uint32_t codePoint = 0;
    char const* const end = text.data() + start + LENGTH;
    auto const [last, error] = std::from_chars(text.data() + start + 2, end, codePoint, 16);
    return error == std::errc() && last == end ? std::optional(codePoint) : std::nullopt;
}

/// Many servers send each letter that is not English like this, and an apostrophe is often one of them. The client has
/// no letters for the numbers in two parts, such as faces.
std::string DecodeUnicode(std::string const& text)
{
    std::string decoded;
    for (std::size_t i = 0; i < text.size(); ++i)
    {
        std::optional<uint32_t> const codePoint = GetUnicodeEscape(text, i);
        if (!codePoint)
        {
            decoded += text[i];
            continue;
        }

        bool const isPart = *codePoint >= 0xD800 && *codePoint <= 0xDFFF;
        if (!isPart && *codePoint >= 0x20)
        {
            AppendUtf8(decoded, *codePoint);
        }

        i += 5;
    }

    return decoded;
}

/// A "|" starts a link or a color, and the client does not show the other ones.
std::string Clean(std::string text)
{
    std::erase_if(text, [](unsigned char c) { return c < 0x20 || c == 0x7F || c == '|'; });
    std::size_t const start = text.find_first_not_of(' ');
    if (start == std::string::npos)
    {
        return "";
    }

    return text.substr(start, text.find_last_not_of(' ') - start + 1);
}
}  // namespace

std::string LlmText::Fill(std::string text, Placeholders const& placeholders)
{
    for (auto const& [name, value] : placeholders)
    {
        PlayerbotTextMgr::replaceAll(text, name, value);
    }

    return text;
}

LlmText::Placeholders LlmText::EscapeForJson(Placeholders placeholders)
{
    for (auto& [name, value] : placeholders)
    {
        value = ::EscapeForJson(value);
    }

    return placeholders;
}

LlmPatterns LlmText::Fill(LlmPatterns patterns, Placeholders placeholders)
{
    for (auto& [name, value] : placeholders)
    {
        value = EscapeForRegex(value);
    }

    return {Fill(patterns.start, placeholders), Fill(patterns.end, placeholders), Fill(patterns.remove, placeholders),
            Fill(patterns.split, placeholders)};
}

void LlmText::LimitContext(std::string& context, std::size_t length, std::size_t maxLength)
{
    if (length <= maxLength)
    {
        return;
    }

    std::size_t const cut = length - maxLength;
    std::size_t const end = cut < context.size() ? context.find_first_of(" .", cut) : std::string::npos;
    context.erase(0, end == std::string::npos ? context.size() : end + 1);
}

std::vector<std::string> LlmText::GetMessages(std::string const& answer, LlmPatterns const& patterns)
{
    // std::regex goes one level deeper with each letter.
    constexpr std::size_t MAX_LENGTH = 4000;

    std::string text = answer;
    std::smatch match;
    if (!patterns.start.empty())
    {
        if (!std::regex_search(answer, match, std::regex(patterns.start)))
        {
            return {};
        }

        text = match.suffix().str();
    }

    text.resize(std::min(text.size(), MAX_LENGTH));
    PlayerbotTextMgr::replaceAll(text, R"(\")", "'");
    text = DecodeUnicode(text);

    if (!patterns.end.empty() && std::regex_search(text, match, std::regex(patterns.end)))
    {
        text = match.prefix().str();
    }

    if (!patterns.remove.empty())
    {
        text = std::regex_replace(text, std::regex(patterns.remove), "");
    }

    std::vector<std::string> messages;
    if (!patterns.split.empty())
    {
        std::regex const split(patterns.split);
        for (std::sregex_iterator part(text.begin(), text.end(), split); part != std::sregex_iterator(); ++part)
        {
            messages.push_back(Clean(part->str()));
        }
    }

    if (messages.empty())
    {
        messages.push_back(Clean(text));
    }

    std::erase(messages, "");
    return messages;
}

std::vector<std::string> LlmText::SplitLongMessage(std::string const& message, std::size_t maxLength)
{
    std::vector<std::string> parts;
    std::string_view rest = message;
    while (rest.size() > maxLength)
    {
        std::size_t end = rest.rfind(' ', maxLength);
        if (end == std::string_view::npos || end == 0)
        {
            // Not in the middle of a letter of several bytes.
            end = maxLength;
            while (end > 1 && (static_cast<unsigned char>(rest[end]) & 0xC0) == 0x80)
            {
                --end;
            }
        }

        parts.emplace_back(rest.substr(0, end));
        rest.remove_prefix(end);
        rest.remove_prefix(std::min(rest.find_first_not_of(' '), rest.size()));
    }

    if (!rest.empty())
    {
        parts.emplace_back(rest);
    }

    return parts;
}

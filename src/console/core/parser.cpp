#include "console/core/parser.hpp"

#include "core/result.hpp"

#include <cctype>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace delta::grfx::console {
    namespace {

        [[nodiscard]] bool isOptionToken(std::string_view token) noexcept {
            return token.size() > 2 && token[0] == '-' && token[1] == '-';
        }

        [[nodiscard]] std::string joinTokens(std::span<std::string_view const> tokens) {
            std::string result;
            for (std::size_t index = 0; index < tokens.size(); ++index) {
                if (index > 0) {
                    result.push_back(' ');
                }
                result.append(tokens[index]);
            }
            return result;
        }

    } // namespace

    core::Result<CommandInvocation> ConsoleParser::parseLine(std::string_view line, CommandSource source) const {
        core::Result<std::vector<std::string>> const token_result = tokenize(line);
        if (!core::ok(token_result)) {
            return core::fail(token_result.error());
        }

        std::vector<std::string_view> views;
        views.reserve(token_result->size());
        for (std::string const &token: *token_result) {
            views.push_back(token);
        }

        return parseTokens(views, source);
    }

    core::Result<CommandInvocation> ConsoleParser::parseTokens(
        std::span<std::string_view const> tokens,
        CommandSource                     source
    ) const {
        if (tokens.empty()) {
            return core::fail(core::ErrorCode::InvalidArgument, "Console command is empty.");
        }

        CommandInvocation invocation{
            .raw_line        = joinTokens(tokens),
            .command_name    = std::string{tokens.front()},
            .positional_args = {},
            .options         = {},
            .source          = source,
        };

        if (invocation.command_name.empty()) {
            return core::fail(core::ErrorCode::InvalidArgument, "Console command name is empty.");
        }

        for (std::size_t index = 1; index < tokens.size(); ++index) {
            std::string_view const token = tokens[index];
            if (!isOptionToken(token)) {
                invocation.positional_args.push_back(std::string{token});
                continue;
            }

            std::string_view option = token.substr(2);
            if (option.empty()) {
                return core::fail(core::ErrorCode::InvalidArgument, "Console option name is empty.");
            }

            std::size_t const equals_index = option.find('=');
            if (equals_index != std::string_view::npos) {
                std::string_view const name  = option.substr(0, equals_index);
                std::string_view const value = option.substr(equals_index + 1);
                if (name.empty()) {
                    return core::fail(core::ErrorCode::InvalidArgument, "Console option name is empty.");
                }
                invocation.options[std::string{name}] = std::string{value};
                continue;
            }

            if (index + 1 < tokens.size() && !isOptionToken(tokens[index + 1])) {
                invocation.options[std::string{option}] = std::string{tokens[index + 1]};
                ++index;
                continue;
            }

            invocation.options[std::string{option}] = "true";
        }

        return invocation;
    }

    core::Result<std::vector<std::string>> ConsoleParser::tokenize(std::string_view line) {
        std::vector<std::string> tokens;
        std::string              current;
        bool                     in_quote    = false;
        char                     quote_char  = '\0';
        bool                     escape_next = false;

        for (char const ch: line) {
            if (escape_next) {
                current.push_back(ch);
                escape_next = false;
                continue;
            }
            if (ch == '\\') {
                escape_next = true;
                continue;
            }
            if (in_quote) {
                if (ch == quote_char) {
                    in_quote = false;
                } else {
                    current.push_back(ch);
                }
                continue;
            }
            if (ch == '"' || ch == '\'') {
                in_quote   = true;
                quote_char = ch;
                continue;
            }
            if (std::isspace(static_cast<unsigned char>(ch)) != 0) {
                if (!current.empty()) {
                    tokens.push_back(std::move(current));
                    current.clear();
                }
                continue;
            }
            current.push_back(ch);
        }

        if (escape_next) {
            return core::fail(core::ErrorCode::ParseError, "Console command has a trailing escape character.");
        }
        if (in_quote) {
            return core::fail(core::ErrorCode::ParseError, "Console command has an unterminated quote.");
        }
        if (!current.empty()) {
            tokens.push_back(std::move(current));
        }

        return tokens;
    }

} // namespace delta::grfx::console

#include "token.hpp"
#include <iostream>
#include <tgbot/tgbot.h>

std::unordered_map<std::uint32_t,std::vector<std::int64_t>> messages;

void deleteAllMessages(TgBot::Bot& bot, std::int64_t chat_id)
{
    for (auto msg : messages[chat_id]) {
        try {
            bot.getApi().deleteMessage(chat_id, msg);
        } catch (const TgBot::TgException& e) {
            std::cerr << "Delete failed for " << msg << ": " << e.what() << '\n';
        }
    }

    messages[chat_id].clear();
}

int main() {
    TgBot::Bot bot{TELEGRAM_BOT_TOKEN};

    bot.getEvents().onCommand("start", [&bot](const TgBot::Message::Ptr& message) {
        deleteAllMessages(bot, message->chat->id);
        TgBot::Message::Ptr my_message = bot.getApi().sendMessage(message->chat->id, "Now you in Cloudlet!");

        messages[message->chat->id].push_back(my_message->messageId);
        messages[message->chat->id].push_back(message->messageId);
    });

    bot.getEvents().onAnyMessage([&bot](const TgBot::Message::Ptr& message) {
        if (message->text.value().find("/", 0) == 0) {
            return;
        }
        deleteAllMessages(bot, message->chat->id);
        messages[message->chat->id].push_back(message->messageId);
    });

    try {
        TgBot::TgLongPoll longPoll(bot);
        std::cout << "Bot started: " << bot.getApi().getMe()->username.value_or("") << std::endl;
        longPoll.startLoop();
    } catch (const TgBot::TgException& e) {
        std::cerr << "Fatal error: " << e.what() << std::endl;
    }
}
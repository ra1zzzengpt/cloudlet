#include <iostream>
#include <sockets/socket.hpp>
#include <sockets/listening_socket/listening_socket.hpp>
#include <thread>
#include <unistd.h>
#include <csignal>
#include <openssl/types.h>
#include <ssl/ctx/ctx_create.hpp>

#include <sockets/epoll_socket.hpp>

#include "handlers/accept.hpp"

namespace
{
    void connectChecking(const std::stop_token& stop_token, IConnectionControllerGateway& connection_controller, ISendQueueGateway& send_queue, EpollSocket& epoll_socket)
    {
        while (!stop_token.stop_requested())
        {
            for (const std::shared_ptr<Connection> connection : connection_controller.get_connections() | std::views::values)
            {
                if (std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now() - connection->get_last_activity()) > std::chrono::seconds(30))
                {
                    Package package{PackageType::Ping,0};
                    Send send = Send::create_package(PackageType::Ping,0,{});
                    send_queue.add(connection->get_connection_id(),std::move(send));
                    if (auto mod = epoll_socket.mod(connection->get_socket().get_fd(), EPOLLIN | EPOLLOUT); !mod.has_value())
                    {
                        std::cerr << mod.error().to_string() << std::endl;
                    }
                }
            }
            std::this_thread::sleep_for(std::chrono::seconds(30));
        }
    }
    Config fillConfig()
    {
        Config config;

        auto readLine = [](const std::string& prompt)
        {
            std::cout << prompt;
            std::cout.flush();
            std::string line;
            std::getline(std::cin, line);
            return line;
        };
        auto ask_while_not = [readLine](const std::string& prompt)
        {
            while (true)
            {
                try
                {
                    return std::stoull(readLine(prompt));
                } catch (std::exception& e)
                {
                    std::cerr << e.what() << '\n';
                    std::cerr.flush();
                }
            }
        };

        config.ip_address  = readLine("Enter ip address: ");
        config.port        = static_cast<std::uint16_t>(ask_while_not("Enter port: "));
        config.backlog     = static_cast<std::uint32_t>(ask_while_not("Enter backlog: "));

        config.path_to_cert_key    = readLine("Enter path to cert key: ");
        config.path_to_private_key = readLine("Enter path to private key: ");

        config.database_username = readLine("Enter database username: ");
        config.database_name     = readLine("Enter database name: ");
        config.database_password = readLine("Enter database password: ");
        config.database_host     = readLine("Enter database host: ");
        config.database_port     = readLine("Enter database port: ");

        config.max_reconnection_attempts = static_cast<std::uint32_t>(ask_while_not("Enter max reconnection attempts: "));
        config.max_events                = static_cast<std::uint32_t>(ask_while_not("Enter max events: "));
        config.default_storage_path      = readLine("Enter default storage path: ");

        return config;
    }
}

int main ()
{
    Storage storage;
    auto config = storage.load_config();
    if (!config.has_value())
    {
        if (config.error().type != PARSE_ERROR && config.error().type != FILE_NOT_FOUND)
        {
            std::cerr << config.error().to_string() << std::endl;
            return EXIT_FAILURE;
        }
        config = std::expected<Config,Error>{fillConfig()};
        if (auto res = storage.save_config(config.value()); !res.has_value())
        {
            std::cerr << res.error().to_string() << std::endl;
            return EXIT_FAILURE;
        }
    }

    storage.set_path(config.value().default_storage_path);

    // todo also take /proc/meminfo
    std::cout << "                  ⢀⣀⣀⣀⣀⣀                  CLOUDLET@let-your-cloud \n";
    std::cout << "               ⡠⠔⠉⠁     ⠉⠑⢄ ⢀⣀⣤⣤⣤⣤⣄⣀\n";
    std::cout << "             ⢀⠎            ⠑⡄⠉⠉⠉⠉⠳⣌⠉⣷     IP ADDRESS: " + config.value().ip_address + "\n";
    std::cout << "       ⢀⠔⠊⠉⠉⠉⠁              ⢱   ⢀⡴⠋⢠⡟     PORT: " + std::to_string(config.value().port) + "\n";
    std::cout << "      ⡰⠁                    ⠘⣤⣤⡴⠋⣀⡴⠋      BACKLOG: " + std::to_string(config.value().backlog) + "\n";
    std::cout << "   ⡠⠔⠒⠁                  ⣀⢤⣲⡽⠛⢁⣤⡾⠝⢄       DATABASE: " + config.value().database_name + " (" + config.value().database_host + ":" + config.value().database_port + ") USER: " + config.value().database_username + " PASSWORD: " + std::string(std::string(config.value().database_password).length(),'*') + "\n";
    std::cout << "  ⢰⠁                ⣀⡠⣤⣶⠿⠞⢋⣡⡴⡾⠟⠉   ⢱      CA PATH: " + config.value().path_to_cert_key + " \n";
    std::cout << "⢀⣆⠘⣄          ⣀⣀⣤⣴⣶⠿⠞⠛⢉⣠⡴⣶⠯⠓⠉       ⡇     KEY PATH: " + config.value().path_to_private_key + "\n";
    std::cout << "⠸⣏⠳⣤⣉⣒⣒⣒⣒⣶⣭⠿⠿⠞⠛⠉⢁⣀⣤⢶⡾⠯⠓⠉          ⡰⠁      \n";
    std::cout << " ⠙⢦⣄⣉⠉⠉⠉⠉⢉⣀⣀⣠⣤⣴⣶⡻⠯⠛⠉⠁           ⢀⡠⠔⠁\n";
    std::cout << "   ⠈⠉⠛⠛⠛⠛⠋⠉⠉⠁  ⠈⠉⠉⠉⠉⠉⠉⠉⠉⠉⠉⠉⠉⠉⠉⠉⠉⠁\n";

    std::signal(SIGPIPE,SIG_IGN);
    auto list = listening_socket(config.value().ip_address, config.value().port, config.value().backlog);

    if (!list.has_value())
    {
        std::cerr << list.error().to_string() << std::endl;
        return EXIT_FAILURE;
    }

    Socket listening_socket{std::move(*list)};

    SSL_CTX* ctx;
    if (auto res = create_ssl_context(config.value().path_to_cert_key, config.value().path_to_private_key); !res.has_value())
    {
        std::cerr << res.error().to_string() << std::endl;
        return EXIT_FAILURE;
    } else
    {
        ctx = res.value();
    }

    EpollSocket epoll_socket{};

    if (auto res = epoll_socket.add(listening_socket.get_fd(), EPOLLIN); !res.has_value())
    {
        std::cout << res.error().to_string() << std::endl;
        return EXIT_FAILURE;
    }

    if (auto res = epoll_socket.add(STDIN_FILENO, EPOLLIN); !res.has_value())
    {
        std::cout << res.error().to_string() << std::endl;
    }

    ConnectionController connection_controller{};
    Database database{config.value().database_host,config.value().database_port,config.value().database_username,config.value().database_name, config.value().database_password,config.value().max_reconnection_attempts};
    SendQueue send_queue;

    std::jthread connection_checker_thread{connectChecking,std::ref(connection_controller),std::ref(send_queue),std::ref(epoll_socket)};
    connection_checker_thread.detach();
    while (true)
    {
        auto wait = epoll_socket.wait();
        if (!wait.has_value())
        {
            std::cout << wait.error().to_string() << std::endl;
            return EXIT_FAILURE;
        }
        for (std::size_t i = 0; i < wait.value(); ++i)
        {
            epoll_event current_event = epoll_socket.get_events()[i];
            std::int32_t current_fd = current_event.data.fd;
            if (current_fd == STDIN_FILENO)
            {
                std::string line;
                std::getline(std::cin, line);
                // todo maybe create command parser for base-admin commands
                if (line == "q")
                {
                    connection_checker_thread.request_stop();
                    std::cout << "Server will shutdown within 30 seconds..." << std::endl;
                    return EXIT_SUCCESS;
                }
                continue;
            }

            if (current_fd == listening_socket.get_fd())
            {
                // accepting all connections
                while (true)
                {
                    if (auto accepted = accept_connection(ctx,listening_socket,epoll_socket,connection_controller); !accepted.has_value())
                    {
                        if (accepted.error().type == EPOLL_BLOCK)
                        {
                            break;
                        }
                        std::cerr << accepted.error().to_string() << std::endl;
                    }
                }
                continue;
            }

            std::shared_ptr<Connection> current_connection = connection_controller.get_connection_by_fd(current_fd);

            if (current_connection == nullptr)
            {
                continue;
            }

            if (current_event.events & EPOLLIN)
            {
                if (auto recved = current_connection->recv(connection_controller,database,storage,send_queue,epoll_socket); !recved.has_value())
                {
                    if (recved.error().type == CONNECTION_CLOSED)
                    {
                        std::cout << recved.error().to_string() << std::endl;
                        continue;
                    }
                    std::cout << recved.error().to_string() << std::endl;
                }
            }
            if (current_event.events & EPOLLOUT)
            {
                if (auto sent = current_connection->send(connection_controller,send_queue); !sent.has_value())
                {
                    if (sent.error().type == CONNECTION_CLOSED)
                    {
                        std::cout << sent.error().to_string() << std::endl;
                        continue;
                    }
                    if (sent.error().type == WOULD_STOP_EPOLLOUT)
                    {
                        if (auto modded = epoll_socket.mod(current_connection->get_socket().get_fd(), EPOLLIN); !modded.has_value())
                        {
                            std::cout << modded.error().to_string() << std::endl;
                        }
                        continue;
                    }
                    std::cout << sent.error().to_string() << std::endl;
                }
            }
        }
    }
}

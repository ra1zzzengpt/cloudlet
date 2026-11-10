#include <iostream>
#include <sockets/socket.hpp>
#include <sockets/listening_socket/listening_socket.hpp>
#include <SERVER_SECRETS.hpp>
#include <thread>
#include <unistd.h>
#include <csignal>
#include <openssl/types.h>
#include <ssl/ctx/ctx_create.hpp>

#include <sockets/epoll_socket.hpp>

#include "handlers/accept.hpp"

namespace
{
    void connectChecking(const std::stop_token& stop_token, ConnectionController& connection_controller, SendQueue& send_queue)
    {
        while (!stop_token.stop_requested())
        {
            for (const std::shared_ptr connection : connection_controller.get_connections() | std::views::values)
            {
                if (std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now() - connection->get_last_activity()) > std::chrono::seconds(30))
                {
                    Package package{Ping,0};
                    Send send = Send::create_package(Ping,0,{});
                    send_queue.add(connection->get_connection_id(),std::move(send));
                }
            }
            std::this_thread::sleep_for(std::chrono::seconds(30));
        }
    }
}

int main ()
{
    // todo also take /proc/meminfo 
    std::cout << "                  ⢀⣀⣀⣀⣀⣀                  CLOUDLET@let-your-cloud \n";
    std::cout << "               ⡠⠔⠉⠁     ⠉⠑⢄ ⢀⣀⣤⣤⣤⣤⣄⣀\n";
    std::cout << "             ⢀⠎            ⠑⡄⠉⠉⠉⠉⠳⣌⠉⣷     IP ADDRESS: " SERVER_IP_ADDRESS "\n";
    std::cout << "       ⢀⠔⠊⠉⠉⠉⠁              ⢱   ⢀⡴⠋⢠⡟     PORT: " + std::to_string(SERVER_PORT) + "\n";
    std::cout << "      ⡰⠁                    ⠘⣤⣤⡴⠋⣀⡴⠋      BACKLOG: " + std::to_string(SERVER_BACKLOG) + "\n";
    std::cout << "   ⡠⠔⠒⠁                  ⣀⢤⣲⡽⠛⢁⣤⡾⠝⢄       DATABASE: " CLOUDLET_DATABASE " (" CLOUDLET_DATABASE_HOST ":" CLOUDLET_DATABASE_PORT ") USER: " CLOUDLET_DATABASE_USER " PASSWORD: " + std::string(std::string(CLOUDLET_DATABASE_PASSWORD).length(),'*') + "\n";
    std::cout << "  ⢰⠁                ⣀⡠⣤⣶⠿⠞⢋⣡⡴⡾⠟⠉   ⢱      CA PATH: " SERVER_PATH_TO_CERT " \n";
    std::cout << "⢀⣆⠘⣄          ⣀⣀⣤⣴⣶⠿⠞⠛⢉⣠⡴⣶⠯⠓⠉       ⡇     KEY PATH: " SERVER_PATH_TO_PRIVATE_KEY "\n";
    std::cout << "⠸⣏⠳⣤⣉⣒⣒⣒⣒⣶⣭⠿⠿⠞⠛⠉⢁⣀⣤⢶⡾⠯⠓⠉          ⡰⠁      \n";
    std::cout << " ⠙⢦⣄⣉⠉⠉⠉⠉⢉⣀⣀⣠⣤⣴⣶⡻⠯⠛⠉⠁           ⢀⡠⠔⠁\n";
    std::cout << "   ⠈⠉⠛⠛⠛⠛⠋⠉⠉⠁  ⠈⠉⠉⠉⠉⠉⠉⠉⠉⠉⠉⠉⠉⠉⠉⠉⠉⠁\n";

    std::signal(SIGPIPE,SIG_IGN);
    auto list = listening_socket(SERVER_IP_ADDRESS, SERVER_PORT,SERVER_BACKLOG);

    if (!list.has_value())
    {
        std::cerr << list.error().to_string() << std::endl;
        return EXIT_FAILURE;
    }

    Socket listening_socket{std::move(*list)};

    SSL_CTX* ctx;
    if (auto res = create_ssl_context(SERVER_PATH_TO_CERT, SERVER_PATH_TO_PRIVATE_KEY); !res.has_value())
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
    Database database{CLOUDLET_DATABASE_HOST,CLOUDLET_DATABASE_PORT,CLOUDLET_DATABASE_USER,CLOUDLET_DATABASE,CLOUDLET_DATABASE_PASSWORD,MAX_RECONNECTION_ATTEMPTS};
    Storage storage{CLOUDLET_DEFAULT_ROOT_PATH};
    SendQueue send_queue;

    std::jthread connection_checker_thread{connectChecking,std::ref(connection_controller),std::ref(send_queue)};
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

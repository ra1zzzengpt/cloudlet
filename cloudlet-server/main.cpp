#include <iostream>
#include <sockets/socket.hpp>
#include <sockets/listening_socket/listening_socket.hpp>
#include <SERVER_SECRETS.hpp>
#include <unistd.h>
#include <boost/beast/http/status.hpp>
#include <openssl/types.h>
#include <ssl/ctx/ctx_create.hpp>

#include <sockets/epoll_socket.hpp>

#include "handlers/accept.hpp"
#include "handlers/connection_handler.hpp"

int main ()
{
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
                if (line == "q")
                {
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

            if (auto handled = connection_handler(current_connection,connection_controller); !handled.has_value())
            {
                std::cout << handled.error().to_string() << std::endl;
            }
        }
    }
}

#include <iostream>
#include <thread>
#include <unistd.h>
#include <csignal>
#include <exception>
#include <openssl/types.h>

#include <cloudlet-server/ssl/ctx/ctx_create.hpp>
#include <cloudlet-server/sockets/socket.hpp>
#include <cloudlet-server/sockets/listening_socket/listening_socket.hpp>
#include <cloudlet-server/sockets/epoll_socket.hpp>
#include <cloudlet-server/handlers/accept.hpp>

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
                    Package package{PackageType::PING,0};
                    Send send = Send::create_package(PackageType::PING,0,{});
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

        // config.ip_address  = readLine("Enter ip address: ");
        // config.port        = static_cast<std::uint16_t>(ask_while_not("Enter port: "));
        // config.backlog     = static_cast<std::uint32_t>(ask_while_not("Enter backlog: "));
        //
        // config.path_to_cert_key    = readLine("Enter path to cert key: ");
        // config.path_to_private_key = readLine("Enter path to private key: ");
        //
        // config.database_username = readLine("Enter database username: ");
        // config.database_name     = readLine("Enter database name: ");
        // config.database_password = readLine("Enter database password: ");
        // config.database_host     = readLine("Enter database host: ");
        // config.database_port     = readLine("Enter database port: ");
        //
        // config.max_reconnection_attempts = static_cast<std::uint32_t>(ask_while_not("Enter max reconnection attempts: "));
        // config.max_events                = static_cast<std::uint32_t>(ask_while_not("Enter max events: "));
        // config.default_storage_path      = readLine("Enter default storage path: ");

    void print_banner(Config& config)
    {
        std::cout << "                  ⢀⣀⣀⣀⣀⣀                  CLOUDLET@let-your-cloud \n";
        std::cout << "               ⡠⠔⠉⠁     ⠉⠑⢄ ⢀⣀⣤⣤⣤⣤⣄⣀\n";
        std::cout << "             ⢀⠎            ⠑⡄⠉⠉⠉⠉⠳⣌⠉⣷     IP ADDRESS: " + config.ip_address + "\n";
        std::cout << "       ⢀⠔⠊⠉⠉⠉⠁              ⢱   ⢀⡴⠋⢠⡟     PORT: " + std::to_string(config.port) + "\n";
        std::cout << "      ⡰⠁                    ⠘⣤⣤⡴⠋⣀⡴⠋      BACKLOG: " + std::to_string(config.backlog) + "\n";
        std::cout << "   ⡠⠔⠒⠁                  ⣀⢤⣲⡽⠛⢁⣤⡾⠝⢄       DATABASE: " + config.database_name + " (" + config.database_host + ":" + config.database_port + ") USER: " + config.database_username + " PASSWORD: " + std::string(std::string(config.database_password).length(),'*') + "\n";
        std::cout << "  ⢰⠁                ⣀⡠⣤⣶⠿⠞⢋⣡⡴⡾⠟⠉   ⢱      CA PATH: " + config.path_to_cert_key + " \n";
        std::cout << "⢀⣆⠘⣄          ⣀⣀⣤⣴⣶⠿⠞⠛⢉⣠⡴⣶⠯⠓⠉       ⡇     KEY PATH: " + config.path_to_private_key + "\n";
        std::cout << "⠸⣏⠳⣤⣉⣒⣒⣒⣒⣶⣭⠿⠿⠞⠛⠉⢁⣀⣤⢶⡾⠯⠓⠉          ⡰⠁      \n";
        std::cout << " ⠙⢦⣄⣉⠉⠉⠉⠉⢉⣀⣀⣠⣤⣴⣶⡻⠯⠛⠉⠁           ⢀⡠⠔⠁\n";
        std::cout << "   ⠈⠉⠛⠛⠛⠛⠋⠉⠉⠁  ⠈⠉⠉⠉⠉⠉⠉⠉⠉⠉⠉⠉⠉⠉⠉⠉⠉⠁\n";
    }

    void print_help()
    {
        std::cout
                << "Cloudlet server\n"
                << "Usage: ./cloudlet-server [ARGUMENT]\n\n"
                << "Arguments:\n"
                << "  help   Show this help message\n"
                << "  init   Generate config.json with default values and explanations\n"
                << "  run    Start the server (default when no arguments are provided)\n";
    }

    void print_config_filling_info()
    {
        std::cout
                << "Guide for filling config.json\n\n"
                << "Server:\n"
                << "  ip_address            Use 0.0.0.0 in Docker, or 127.0.0.1 locally\n"
                << "  port                  Default cloudlet-server port (8787)\n"
                << "  backlog               Listen backlog for the main server (default: 256)\n"
                << "  max_events            Max events for the main server (must be <= backlog)\n\n"
                << "Database:\n"
                << "  database_host         Docker database service name (e.g. db) or database IP\n"
                << "  database_port         Default PostgreSQL port (5432)\n"
                << "  database_name         Database name\n"
                << "  database_username     Database username\n"
                << "  database_password     Database password\n\n"
                << "Storage & TLS:\n"
                << "  default_storage_path  Path inside the container matching your Compose volume\n"
                << "  path_to_cert_key      Certificate path inside your Docker volume\n"
                << "  path_to_private_key   Private key path inside your Docker volume\n";
    }
}

int run_server (int argc, char* argv[])
{
    Storage storage{"config.json"};
    if (argc > 1)
    {
        std::string arg{argv[1]};
        if (arg == "help")
        {
            print_help();
            return EXIT_SUCCESS;
        }
        if (arg == "init")
        {
            Config config = Config::defaults();
            if (auto saved = storage.save_config(config); !saved.has_value())
            {
                std::cerr << saved.error().to_string() << std::endl;
                return EXIT_FAILURE;
            }
            print_config_filling_info();
            return EXIT_SUCCESS;
        }
        if (arg == "run")
        {
            std::cout << "Starting server..." << std::endl;
        } else
        {
            std::cout << "Unknown argument: " << arg << ". Please, use ./cloudlet-server help." << std::endl;
            return EXIT_FAILURE;
        }
    }
    auto config = storage.load_config();
    if (!config.has_value())
    {
        std::cerr << config.error().to_string() << std::endl;
        return EXIT_FAILURE;
    }

    storage.set_path(config.value().default_storage_path);

    if (isatty(STDOUT_FILENO))
    {
        print_banner(config.value());
    }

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

    if (isatty(STDIN_FILENO))
    {
        if (auto res = epoll_socket.add(STDIN_FILENO, EPOLLIN); !res.has_value())
        {
            std::cerr << res.error().to_string() << std::endl;
        }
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
                        if (accepted.error().type == ErrType::EPOLL_BLOCK)
                        {
                            break;
                        }
                        std::cerr << accepted.error().to_string() << std::endl;
                        // Do not spin forever on a persistent accept/epoll error.
                        break;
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
                    if (recved.error().type == ErrType::CONNECTION_CLOSED)
                    {
                        std::cout << recved.error().to_string() << std::endl;
                        continue;
                    }
                    if (recved.error().type == ErrType::RECV_CONNECTION)
                    {
                        connection_controller.remove_connection(current_connection->get_connection_id());
                        continue;
                    }
                    std::cout << recved.error().to_string() << std::endl;
                }
            }
            if (current_event.events & EPOLLOUT)
            {
                if (auto sent = current_connection->send(connection_controller,send_queue); !sent.has_value())
                {
                    if (sent.error().type == ErrType::CONNECTION_CLOSED)
                    {
                        std::cout << sent.error().to_string() << std::endl;
                        continue;
                    }
                    if (sent.error().type == ErrType::EPOLL_BLOCK)
                    {
                        // Keep EPOLLOUT enabled to resume the pending write when the socket is writable.
                        continue;
                    }
                    if (sent.error().type == ErrType::WOULD_STOP_EPOLLOUT)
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

int main (int argc, char* argv[])
{
    try
    {
        return run_server(argc, argv);
    }
    catch (const ServerError& error)
    {
        std::cerr << error.to_string() << std::endl;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << std::endl;
    }
    catch (...)
    {
        std::cerr << "unknown error" << std::endl;
    }
    return EXIT_FAILURE;
}

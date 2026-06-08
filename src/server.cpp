#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <arpa/inet.h>

#include <iostream>
#include <thread>
#include <vector>

void process(int client_fd){
    std::vector<char> data_buffer(4096); 
    std::string client_message;
    
    while(true){
        ssize_t bytes_received = recv(client_fd, data_buffer.data(), data_buffer.size(), 0);

        if (bytes_received > 0) {
            // Append only the newly arrived chunk of bytes
            client_message.append("From server : ");
            client_message.append(data_buffer.data(), bytes_received);

            // Send the data
            ssize_t bytesSent = send(client_fd, client_message.c_str(), client_message.size(), 0);

            if (bytesSent == -1) {
                // Handle error (e.g., client disconnected)
            }

            client_message.clear();
        } 
        else if (bytes_received == 0) {
            std::cout << "Connection closed by peer.\n";
            break;
        } 
        else {
            // Check for non-fatal errors if your socket is non-blocking
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                continue; 
            }
            std::cerr << "Recv failed with error code: " << errno << "\n";
            break;
        }        

    }   
}

int main(int argc, char* argv[]){
    // create the socket
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if( server_fd < 0){
        std::cerr << "Error creating socket \n";
        close(server_fd);
        return 1;
    }

    // set socket to reuse in case of server restart
    int opt = 1;
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
    {
        std::cerr << "Socket option error \n";
        close(server_fd);
        return 1;
    }

    // bind the to a port
    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port   = htons(8080);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    if(bind(server_fd, reinterpret_cast<sockaddr*>(&server_addr), sizeof(server_addr)) < 0){
        std::cerr << "Socket binding failed \n";
        close(server_fd);
        return 1;
    }

    // listen to the port for incomming connections
    listen(server_fd, 10);

    std::vector<std::thread> connections;

    while(true){
        // accept the connections on the port
        sockaddr_in client_addr{};
        socklen_t client_len = sizeof(client_addr);

        // 6. Accept the client connection (Blocks here until a client connects)
        int client_fd = accept(server_fd, reinterpret_cast<sockaddr*>(&client_addr), &client_len);
        if (client_fd < 0) {
            std::cerr << "Accept failed\n";
            close(server_fd);
            return 1;
        }

        char client_ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &client_addr.sin_addr, client_ip, INET_ADDRSTRLEN);
        std::cout << "Connection accepted from " << client_ip << ":" << ntohs(client_addr.sin_port) << "\n";

        connections.push_back( std::thread(process, client_fd));
    }


    for (auto& conn : connections)
    {
        conn.join();
    }
    

    return 0;
}
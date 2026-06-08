#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <arpa/inet.h>

#include <iostream>
#include <thread>
#include <vector>


int main(){
    // create the fd for socket
    int client_socket = socket(AF_INET, SOCK_STREAM, 0);
    if( client_socket < 0){
        std::cerr << "Error creating socket \n";
        close(client_socket);
        return 1;
    }

    // bind the to a port
    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port   = htons(8080);
    // Convert IP address from string to binary format
    if (inet_pton(AF_INET, "127.0.0.1", &server_addr.sin_addr) <= 0) {
        std::cerr << "Invalid address or address not supported" << std::endl;
        close(client_socket);
        return -1;
    }

    // connect to the server
    if(connect(client_socket, reinterpret_cast<sockaddr*>(&server_addr), sizeof(server_addr) )<0){
        std::cerr << "Could not connect to the server \n";
    }

    char buffer[1024] = {0};
    // send and receive
    while(true){
        std::string message = "Hello From Client";

        // Send the data
        ssize_t bytesSent = send(client_socket, message.c_str(), message.size(), 0);


        int bytesReceived = recv(client_socket, buffer, sizeof(buffer) - 1, 0);
        if (bytesReceived > 0) {
            std::cout << "Server response: " << buffer << std::endl;
        }

        std::this_thread::sleep_for(std::chrono::seconds(10));
    }
    
    close(client_socket);
    return 0;
}
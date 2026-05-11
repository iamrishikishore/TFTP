#include "tftp.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <fcntl.h>

//Mode operation
int mode = 1;

void handle_client(int sockfd, struct sockaddr_in client_addr, socklen_t client_len, tftp_packet *packet);

int main() {
    int sockfd;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len = sizeof(client_addr);
    tftp_packet packet;


    // Create UDP socket
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if(sockfd < 0)
    {
        perror("socket");
        exit(1);
    }

    // Set up server address
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = inet_addr(SERVER_IP_ADDRESS);
    server_addr.sin_port = htons(PORT);
   

    // Bind the socket
    int binding = bind(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr));
    if(binding == -1)
    {
        perror("bind");
        exit(1);
    }
  

    printf("TFTP Server listening on port %d...\n", PORT);

    // Main loop to handle incoming requests
    while (1)
    {
        int n = recvfrom(sockfd, &packet, BUFFER_SIZE, 0, (struct sockaddr *)&client_addr, &client_len);
        if (n < 0)
        {
            perror("Receive failed\n");
            continue;
        }
        handle_client(sockfd, client_addr, client_len, &packet);
    }

    close(sockfd);
    return 0;
}

void handle_client(int sockfd, struct sockaddr_in client_addr, socklen_t client_len, tftp_packet *packet) 
{
    // Extract the TFTP operation (read or write) from the received packet
    // and call send_file or receive_file accordingly
    if(packet->opcode == WRQ)
    {
        mode = packet->body.request.mode;
        //Calling the receive file function
        receive_file(sockfd, client_addr, client_len, packet->body.request.filename);
        printf("INFO : File transferred successfully\n");
    }
    else if(packet->opcode == RRQ)
    {
        send_file(sockfd, client_addr, client_len, packet->body.request.filename);
    }
    else if(packet->opcode == DISCONNECT)
    {
        printf("INFO : Server disconnected and terminated successfully\n");
        close(sockfd);
        exit(0);
    }
    else
    {
        printf("ERROR : Invalid request\n");
        return;
    }
}





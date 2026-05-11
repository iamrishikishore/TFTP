#include "tftp.h"
#include "tftp_client.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <ctype.h>
#include <fcntl.h>

int main() {
    //char command[256];
    tftp_client_t client;
    memset(&client, 0, sizeof(client));  // Initialize client structure

    // Main loop for command-line interface
    // while (1) {
    //     printf("tftp> ");
    //     fgets(command, sizeof(command), stdin);

    //     // Remove newline character
    //     command[strcspn(command, "\n")] = 0;

    //     // Process the command
    //     process_command(&client, command);
    // }

    char op, connect_flag = 0;
    do
    {
        //Writing the menu
        printf("What do you want to do?\n1. Connect\n2. Put\n3. Get\n4. Mode\n5. Exit\nEnter your choice: ");
        scanf(" %c", &op);

        switch (op)
        {
            case '1':
                if(connect_flag)
                    printf("ERROR : Server and client already connected\n");
                else
                {
                    printf("--------------------------------------------------------------------\n");
                    connect_to_server(&client);
                    connect_flag = 1;
                    printf("--------------------------------------------------------------------\n");
                }
                break;
            case '2':
                if(!connect_flag)
                {
                    printf("ERROR : Server and client are not connected yet.\n");
                }
                else
                {
                    printf("--------------------------------------------------------------------\n");
                    printf("Enter the filename you want to send to the server: ");
                    char file[30];
                    scanf("%s", file);
                    put_file(&client, file);
                    printf("--------------------------------------------------------------------\n");
                }
                break;
            case '3':
                if(!connect_flag)
                {
                    printf("ERROR : Server and client are not connected yet.\n");
                }
                else
                {
                    printf("--------------------------------------------------------------------\n");
                    printf("Enter the filename you want to receive from the server: ");
                    char file[30];
                    scanf("%s", file);
                    get_file(&client, file);
                    printf("--------------------------------------------------------------------\n");
                }
                break;
            case '4':
                printf("--------------------------------------------------------------------\n");
                mode_change();
                printf("--------------------------------------------------------------------\n");
                break;
            case '5':
                if(!connect_flag)
                {
                    printf("ERROR : Server and client are not connected yet.\nINFO : Need to terminate the server manually\n");
                }
                else
                {
                    printf("--------------------------------------------------------------------\n");
                    printf("Exiting the program... \n");
                    disconnect(&client);
                    printf("--------------------------------------------------------------------\n");
                    exit(0);
                }
                break;
            default:
                printf("--------------------------------------------------------------------\n");
                printf("Invalid choice. Try again\n");
                printf("--------------------------------------------------------------------\n");
        }
    } while (op != '5');

    close(client.sockfd);
    

    return 0;
}

// This function is to initialize socket with given server IP, no packets sent to server in this function
void connect_to_server(tftp_client_t *client)
{
    // Create UDP socket
    int sock_fd;

    if((sock_fd = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
    {
        printf("ERROR : Cannot create socket for client\n");
        exit(1);
    }
    client->sockfd = sock_fd;

    //Validating Server's IP Address and Port Number
    strcpy(client->server_ip , SERVER_IP_ADDRESS);
    int i = 0, count = 0;
    while(client->server_ip[i])
    {
        if(i == 0 && client->server_ip[i] == '.')
        {
            printf("ERROR : Invalid IP Address. Starting is a decimal point\n");
            exit(1);
        }
        else
        {
            if(client->server_ip[i] == '.' && !isdigit((unsigned char)client->server_ip[i + 1]))
            {
                printf("ERROR : Invalid IP Address. After a decimal point, an integer should be present\n");
                exit(1);
            }
            else if(client->server_ip[i] == '.')
                count++;
        }
        i++;
    }
    if(count != 3)
    {
        printf("ERROR : Invalid IP Address. Incorrect number of decimal points\n");
        exit(1);
    }

    /******************************VALIDATE PORT NUMBER!************************************/
    if(PORT < 1024 || PORT > 66536)
    {
        printf("ERROR : Invalid Port Number\n");
        exit(1);
    }

    //Populating the structure server_address with server address details
    client->server_addr.sin_family = AF_INET;
    client->server_addr.sin_addr.s_addr = inet_addr( SERVER_IP_ADDRESS);
    client->server_addr.sin_port = htons(PORT);
    client->server_len = sizeof(client->server_addr);

    printf("INFO : Connection established successfully\n");

}

void put_file(tftp_client_t *client, char *filename)
{

    send_file(client->sockfd, client->server_addr, client->server_len, filename);

}

void get_file(tftp_client_t *client, char *filename) 
{
    
    receive_file(client->sockfd, client->server_addr, client->server_len, filename);
  
}

void disconnect(tftp_client_t *client)
{
    //For disconnecting the server as well
    tftp_packet disconnect_packet;
    memset(&disconnect_packet, 0, sizeof(disconnect_packet));

    disconnect_packet.opcode = DISCONNECT;
    disconnect_packet.body.disc_packet.op = 1;
    sendto(client->sockfd, &disconnect_packet, sizeof(disconnect_packet), 0, (struct sockaddr *)&client->server_addr, sizeof(client->server_addr));

    close(client->sockfd);


   
}
// void send_request(int sockfd, sockaddr_in server_addr, char *filename, int opcode)
// {

// }

// void receive_request(int sockfd, sockaddr_in server_addr, char *filename, int opcode)
// {
// }
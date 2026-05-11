/* Common file for server & client */

#include "tftp.h"

//global variable for 'mode' (Normal mode is the default mode)
int mode = 1;

void send_file(int sockfd, struct sockaddr_in server_addr, socklen_t server_len, char *filename) 
{
    //This function is for 'put' operation in CLIENT

    //Finding out of the mentioned file exits or not
    int file_fd = open(filename, O_RDONLY, 0644);

    if(file_fd == -1)
    {
        printf("ERROR : %s does not exist\n", filename);
        return;
    }

    //Declaring the packet to send
    tftp_packet packet;
    memset(&packet, 0, sizeof(packet));

    //Sending the filename and operation
    packet.opcode = WRQ;
    strcpy(packet.body.request.filename, filename);
    //Inserting the global variable 'mode'
    packet.body.request.mode = mode;

    sendto(sockfd, &packet, sizeof(packet), 0, (struct sockaddr *)&server_addr, sizeof(server_addr));

    //Receiving the acknowledgement packet
    recvfrom(sockfd, &packet, sizeof(packet), 0, (struct sockaddr *)&server_addr, &server_len);

    //Checking if it's success or failure from the server's side
    if(packet.body.ack_packet.block_number == -1)
    {
        printf("ERROR : Server is not ready to do 'put' operation\n");
        return;
    }
    else if(packet.body.ack_packet.block_number == 0)
    {
        //Server is ready to do 'put' operation
        int ret = 0, count = 1;
        tftp_packet data_packet, ack_packet;
        memset(&data_packet, 0, sizeof(data_packet));
        memset(&ack_packet, 0, sizeof(ack_packet));
        
        do
        {
            data_packet.opcode = DATA;
            //Reading the file contents
            if(mode == 1)   //Normal mode is, reading the data 512 bytes at a time
                ret = read(file_fd, data_packet.body.data_packet.data, BUFFER_SIZE);
            else if(mode == 2)  //Octet mode is, reading the data 1 byte at a time
                ret = read(file_fd, data_packet.body.data_packet.data, 1);
            else if(mode == 3)  //Net ascii mode is, reading the data 512 bytes at a time
            {                   //but every '\n' will be changed to '\r\n'
                net_ascii(file_fd, &ret, &data_packet);
            }
            
            //Setting the no. of bytes read to the flag
            data_packet.body.data_packet.flag = ret;
            data_packet.opcode = DATA;

            //Setting the block number
            data_packet.body.data_packet.block_number = count;

            //Sending the buffer to the server
            sendto(sockfd, &data_packet, sizeof(data_packet), 0, (struct sockaddr *)&server_addr, sizeof(server_addr));

            //Receiving the ack packet
            recvfrom(sockfd, &ack_packet, sizeof(ack_packet), 0, (struct sockaddr *)&server_addr, &server_len);

            //Checking if the block numbers are the same or not
            while(ack_packet.opcode == ACK && ack_packet.body.ack_packet.block_number != count  && ack_packet.body.ack_packet.flag != ret)
            {
                //Sending the buffer to the server
                sendto(sockfd, &data_packet, sizeof(data_packet), 0, (struct sockaddr *)&server_addr, sizeof(server_addr));

                //Receiving the ack packet
                recvfrom(sockfd, &ack_packet, sizeof(ack_packet), 0, (struct sockaddr *)&server_addr, &server_len);
            }

            count++;
        } while (ret > 0);
        
    }

    close(file_fd);
    
}

void receive_file(int sockfd, struct sockaddr_in server_addr, socklen_t server_len, char *filename) 
{
    //This function is for 'get' operation in CLIENT

    //Declaring a packet for sending write request
    tftp_packet ack_packet;
    memset(&ack_packet, 0, sizeof(ack_packet));

    //Filling up the required contents
    ack_packet.opcode = RRQ;
    strcpy(ack_packet.body.request.filename, filename);
    ack_packet.body.request.mode = mode;

    //Sending the ack packet to server
    sendto(sockfd, &ack_packet, sizeof(ack_packet), 0, (struct sockaddr *)&server_addr, sizeof(server_addr));

    //Receiving the ack packet from server
    recvfrom(sockfd, &ack_packet, sizeof(ack_packet), 0, (struct sockaddr *)&server_addr, &server_len);

    //Checking if the ack is success or failure
    if(ack_packet.opcode == ACK && ack_packet.body.ack_packet.block_number == -1)
    {
        printf("ERROR : Server is not ready to do 'put' operation\n");
        return;
    }
    else if(ack_packet.opcode == ACK && ack_packet.body.ack_packet.block_number == 0)
    {
        //Server is ready to do 'get' operation

        //Creating the required file if it does not exist. Truncating it if it exists
        int file_fd = open(filename, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        
        //Sending the ack packet to server again to tell it to start sending the data
        memset(&ack_packet, 0, sizeof(ack_packet));
        ack_packet.opcode = ACK;
        ack_packet.body.ack_packet.block_number = -2; //To indicate about start sending the data
        sendto(sockfd, &ack_packet, sizeof(ack_packet), 0, (struct sockaddr *)&server_addr, sizeof(server_addr));

        //Initialising the packet for reception
        tftp_packet data_packet;
        memset(&data_packet, 0, sizeof(data_packet));

        do
        {
            //Receiving the data packet from the server
            recvfrom(sockfd, &data_packet, sizeof(data_packet), 0, (struct sockaddr *)&server_addr, &server_len);

            //Writing the received data into the newly created/truncated file
            write(file_fd, data_packet.body.data_packet.data, data_packet.body.data_packet.flag);

            //Reinitialising the ack packet each time for sending
            memset(&ack_packet, 0, sizeof(ack_packet));

            //Filling the required contents and sending
            ack_packet.opcode = ACK;
            ack_packet.body.ack_packet.block_number = data_packet.body.data_packet.block_number;
            ack_packet.body.ack_packet.flag = data_packet.body.data_packet.flag;

            sendto(sockfd, &ack_packet, sizeof(ack_packet), 0, (struct sockaddr *)&server_addr, sizeof(server_addr));

        } while (data_packet.body.data_packet.flag);

        printf("INFO : File transferred successfully\n");

        close(file_fd);
        
    }
    
}

void mode_change()
{
    if(mode == 1)
        printf("Currently it is set to NORMAL mode\n");
    else if(mode == 2)
        printf("Currently it is set to OCTET mode\n");
    else if(mode == 3)
        printf("Currently it is set to NET ASCII mode\n");

    printf("Which mode do you prefer?\n1. Normal\n2. Octet\n3. Net Ascii\n");
    scanf("%d", &mode);
}

void net_ascii(int file_fd, int *ret, tftp_packet *data_packet)
{
    //Initialising ret contents to 0
    *ret = 0;

    char ch = 0;
    while(read(file_fd, &ch, 1) == 1 && *ret <= 512)
    {
        if(ch == '\n')
        {
            data_packet->body.data_packet.data[(*ret)++] = '\r';
            data_packet->body.data_packet.data[(*ret)++] = ch;
        }
        else
        {
            data_packet->body.data_packet.data[(*ret)++] = ch;
        }
    }
}
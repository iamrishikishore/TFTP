/* Common file for server & client */

#include "tftp.h"
extern int mode;

void send_file(int sockfd, struct sockaddr_in client_addr, socklen_t client_len, char *filename) 
{
    //This function is for 'GET' operation for SERVER

    //Declaring and initialising an ack packet
    tftp_packet ack_packet;
    memset(&ack_packet, 0, sizeof(ack_packet));

    //Opening the required file, if not present, error message is sent
    int file_fd = open(filename, O_RDONLY, 0644);
    if(file_fd == -1)
    {
        perror("open");

        //Filling the ack packet with failure msg
        ack_packet.opcode = ACK;
        ack_packet.body.ack_packet.block_number = -1;
        
        //Sending the ack packet
        sendto(sockfd, &ack_packet, sizeof(ack_packet), 0, (struct sockaddr *)&client_addr, sizeof(client_addr));
        return;
    }

    //Filling the ack packet with success msg
    ack_packet.opcode = ACK;
    ack_packet.body.ack_packet.block_number = 0;

    //Sending the ack packet
    sendto(sockfd, &ack_packet, sizeof(ack_packet), 0, (struct sockaddr *)&client_addr, sizeof(client_addr));

    //Receiving the ack packet for sending the data
    recvfrom(sockfd, &ack_packet, sizeof(ack_packet), 0, (struct sockaddr *)&client_addr, &client_len);

    if(ack_packet.opcode == ACK && ack_packet.body.ack_packet.block_number == -2)
    {
        //Server is ready to send the data

        //Initialising the packet for transmission
        tftp_packet data_packet;
        memset(&data_packet, 0, sizeof(data_packet));
        int ret = 0, count = 1;

        do
        {
            //Reading from the file
            if(mode == 1)   //Normal mode is, reading the data 512 bytes at a time
                ret = read(file_fd, data_packet.body.data_packet.data, BUFFER_SIZE);
            else if(mode == 2)  //Octet mode is, reading the data 1 byte at a time
                ret = read(file_fd, data_packet.body.data_packet.data, 1);
            else if(mode == 3)  //Net ascii mode is, reading the data 512 bytes at a time
            {                   //but every '\n' will be changed to '\r\n'
                net_ascii(file_fd, &ret, &data_packet);
            }

            //Initialising the block number and flag
            data_packet.opcode = DATA;
            data_packet.body.data_packet.block_number = count;
            data_packet.body.data_packet.flag = ret;

            //Sending the data packet to client
            sendto(sockfd, &data_packet, sizeof(data_packet), 0, (struct sockaddr *)&client_addr, sizeof(client_addr));

            //Receiving the ack packet from the client
            recvfrom(sockfd, &ack_packet, sizeof(ack_packet), 0, (struct sockaddr *)&client_addr, &client_len);

            //Validating whether the received ack packet has the correct details
            while(ack_packet.opcode == ACK && ack_packet.body.ack_packet.block_number != count && ack_packet.body.ack_packet.flag != ret)
            {
                //Sending the data packet to client
                sendto(sockfd, &data_packet, sizeof(data_packet), 0, (struct sockaddr *)&client_addr, sizeof(client_addr));

                //Receiving the ack packet from the client
                recvfrom(sockfd, &ack_packet, sizeof(ack_packet), 0, (struct sockaddr *)&client_addr, &client_len);
            }

            count++;
        } while (ret > 0);
        
    }

}

void receive_file(int sockfd, struct sockaddr_in client_addr, socklen_t client_len, char *filename) 
{
    //This function is for 'PUT' operation for SERVER

    //Creating the file if it doesn't exist. If it does, it's truncated
    int file_fd = open(filename, O_WRONLY | O_CREAT | O_TRUNC, 0644);

    //Creating and filling the contents for acknowlegement
    tftp_packet ack_packet;
    memset(&ack_packet, 0, sizeof(ack_packet));

    ack_packet.opcode = ACK;
    ack_packet.body.ack_packet.block_number = 0;

    //Sending the ack packet
    sendto(sockfd, &ack_packet, sizeof(ack_packet), 0, (struct sockaddr *)&client_addr, sizeof(client_addr));

    //For data receiving
    tftp_packet data_packet;
    memset(&data_packet, 0, sizeof(data_packet));
    memset(&ack_packet, 0, sizeof(ack_packet));

    do
    {
        //Receive the data packet
        recvfrom(sockfd, &data_packet, sizeof(data_packet), 0, (struct sockaddr *)&client_addr, &client_len);

        //Writing the contents into the file
        write(file_fd, data_packet.body.data_packet.data, data_packet.body.data_packet.flag);

        //Setting up the ack packet
        ack_packet.opcode = ACK;
        ack_packet.body.ack_packet.block_number = data_packet.body.data_packet.block_number;
        ack_packet.body.ack_packet.flag = data_packet.body.data_packet.flag;

        //Sending the ack packet
        sendto(sockfd, &ack_packet, sizeof(ack_packet), 0, (struct sockaddr *)&client_addr, sizeof(client_addr));
    } while (data_packet.body.data_packet.flag);

    close(file_fd);
    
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
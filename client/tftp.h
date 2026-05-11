/* Common file for server & client*/

#ifndef TFTP_H
#define TFTP_H

#include <stdio.h>
#include <stdint.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>

#define PORT 6969
#define BUFFER_SIZE 512  // TFTP data packet size (512 bytes data + 4 bytes header)
#define SERVER_IP_ADDRESS   "127.0.0.1"
//#define TIMEOUT_SEC 5    // Timeout in seconds

// TFTP OpCodes
typedef enum {
    RRQ = 1,  // Read Request
    WRQ = 2,  // Write Request
    DATA = 3, // Data Packet
    ACK = 4,  // Acknowledgment
    DISCONNECT = 5 // Disconnect Packet
} tftp_opcode;

// TFTP Packet Structure
typedef struct {
    uint16_t opcode; // Operation code (RRQ/WRQ/DATA/ACK/ERROR)
    union {
        struct {
            char filename[256];
            uint16_t mode;  // Typically 1
        } request;  // RRQ and WRQ
        struct {
            int block_number;
            char data[512];
            uint16_t flag;  //No. of data sent
        } data_packet; // DATA
        struct {
            int block_number;
            uint16_t flag; //No of data sent by the other party
        } ack_packet; // ACK
        struct {
            uint8_t op;
        } disc_packet; // DISCONNECT
    } body;
} tftp_packet;

void send_file(int sockfd, struct sockaddr_in client_addr, socklen_t client_len, char *filename);
void receive_file(int sockfd, struct sockaddr_in client_addr, socklen_t client_len, char *filename);
void mode_change();
void net_ascii(int file_fd, int *ret, tftp_packet *data_packet);

#endif // TFTP_H

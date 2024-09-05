/*
 * Copyright © Stéphane Raimbault <stephane.raimbault@gmail.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <errno.h>
#include <modbus.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <sys/socket.h>
#include <fcntl.h>   // For non-blocking mode
#include <errno.h>
#include <stdbool.h>
#include <sys/select.h>

#include "unit-test.h"

#define MAX_CONNECTIONS 10
#define MODBUS_TCP_MAX_ADU_LENGTH 260

int main(int argc, char *argv[])
{
    int server_socket = -1;
    modbus_t *ctx;
    modbus_mapping_t *mb_mapping;
    int rc;
    int i;
    uint8_t *query;
    int header_length;
    
    int              client_sockets[MAX_CONNECTIONS] = {0};
    int              max_sd, sd, new_socket, activity, valread;
    fd_set           readfds;

 
    ctx = modbus_new_tcp( NULL, 1502);
    //ctx = modbus_new_tcp( "0.0.0.0", 1502);
    query = malloc(MODBUS_TCP_MAX_ADU_LENGTH);
    

    header_length = modbus_get_header_length(ctx);

    modbus_set_debug(ctx, TRUE);

    mb_mapping = modbus_mapping_new_start_address(UT_BITS_ADDRESS, //0x130
                                                  UT_BITS_NB,    //0x25
                                                  UT_INPUT_BITS_ADDRESS, //0x1C4
                                                  UT_INPUT_BITS_NB, //0x16
                                                  UT_REGISTERS_ADDRESS, //0x160
                                                  UT_REGISTERS_NB_MAX,  //0x20
                                                  UT_INPUT_REGISTERS_ADDRESS, //0x108
                                                  UT_INPUT_REGISTERS_NB); //01
    if (mb_mapping == NULL) {
        fprintf(stderr, "Failed to allocate the mapping: %s\n", modbus_strerror(errno));
        modbus_free(ctx);
        return -1;
    }

    // Examples from PI_MODBUS_300.pdf.
    //   Only the read-only input values are assigned. 

    // Initialize input values that's can be only done server side.
    //typedef struct _modbus_mapping_t {
    //    int nb_bits;           // Number of bits (Coils)
    //    int nb_input_bits;     // Number of input bits (Discrete inputs)
    //    int nb_input_registers;// Number of input registers
    //    int nb_registers;      // Number of holding registers
    //    
    //    uint8_t *tab_bits;              // Array to store Coils
    //    uint8_t *tab_input_bits;        // Array to store Discrete Inputs
    //    uint16_t *tab_input_registers;  // Array to store Input Registers
    //    uint16_t *tab_registers;        // Array to store Holding Registers
    //} modbus_mapping_t;
    
    modbus_set_bits_from_bytes(
        mb_mapping->tab_bits, 0, UT_BITS_NB, UT_BITS_TAB);
    
    modbus_set_bits_from_bytes(
        mb_mapping->tab_input_bits, 0, UT_INPUT_BITS_NB, UT_INPUT_BITS_TAB);

    /* Initialize values of INPUT REGISTERS */
    for (i = 0; i < UT_INPUT_REGISTERS_NB; i++) {
        mb_mapping->tab_input_registers[i] = UT_INPUT_REGISTERS_TAB[i];
    }

    printf("Listening.....\n");
    server_socket = modbus_tcp_listen(ctx, MAX_CONNECTIONS);
    fcntl(server_socket, F_SETFL, O_NONBLOCK);
    printf("Accepting.....\n");
    //modbus_tcp_accept(ctx, &server_socket);
    

    for (;;) 
    {
        FD_ZERO(&readfds);
        FD_SET(server_socket, &readfds);
        max_sd = server_socket;
        
        // Add valid client sockets to the read set
        for (int i = 0; i < MAX_CONNECTIONS; i++) {
            sd = client_sockets[i];
            if (sd > 0) {
                FD_SET(sd, &readfds);
            }
            if (sd > max_sd) {
                max_sd = sd;
            }
        }    
        
        //timeout.tv_sec = 0;  //every loop, we need assign timeout again
        //timeout.tv_usec = 1000;
        // Wait for activity on any of the sockets (server or client)
        //activity = select(max_sd + 1, &readfds, NULL, NULL, &timeout);
        activity = select(max_sd + 1, &readfds, NULL, NULL, NULL);
        if ((activity < 0) && (errno != EINTR))
        {
            //dbg_perror ("select");
            //sleep(2);
            //modbusstate = SM_CLOSE_SOCK;
            break;
        }
        
        /****
        else if (activity == -1 ) //|| activity == 0)  // it is not an error
        {
        	break;
        }
        else if (activity == 0 ) //timeout
        {
        	dbg_printf("Timeout\n");
        	break;
        }
        ****/
        // Check if there’s activity on the server socket (new connection)
        if (FD_ISSET(server_socket, &readfds)) 
        {
            printf("Accepting.....\n");
            new_socket = modbus_tcp_accept(ctx, &server_socket);
            if (new_socket == -1) 
            {
                if (errno != EAGAIN && errno != EWOULDBLOCK) 
                {
                    printf("Failed to accept new connection: %s\n", modbus_strerror(errno));
                }
            } 
            else 
            {
                printf("New connection accepted\n");
                // Add new socket to array of client sockets
                for (int i = 0; i < MAX_CONNECTIONS; i++) 
                {
                    if (client_sockets[i] == 0) 
                    {
                        client_sockets[i] = new_socket;
                        fcntl(new_socket, F_SETFL, O_NONBLOCK); // Set new socket to non-blocking mode
                        break;
                    }
                }
            }
        }
        
        
        // Check for activity on client sockets (incoming data)
        for (int i = 0; i < MAX_CONNECTIONS; i++) 
        {
            sd = client_sockets[i];
        
            if (FD_ISSET(sd, &readfds)) 
            {
                valread = modbus_receive(ctx, query);
                if (valread > 0) 
                {
                    rc = modbus_reply(ctx, query, rc, mb_mapping);
                    if (rc == -1) {
                        break;
                    }
                } 
                else if (valread == -1 && errno != EAGAIN && errno != EWOULDBLOCK) 
                {
                    printf("Client disconnected\n");
                    close(sd);
                    client_sockets[i] = 0;
                }
            }
        }
        /***
        
        do {
            rc = modbus_receive(ctx, query);
            // Filtered queries return 0 /
            printf("Receiving.....\n");
        } while (rc == 0);

        // The connection is not closed on errors which require on reply such as
        //   bad CRC in RTU. 
        if (rc == -1 && errno != EMBBADCRC) {
            // Quit 
            break;
        }
        printf("Reply....\n");
        rc = modbus_reply(ctx, query, rc, mb_mapping);
        if (rc == -1) {
            break;
        }
        ***/
    }

    printf("Quit the loop: %s\n", modbus_strerror(errno));

    if (server_socket != -1) {
        close(server_socket);
    }
    modbus_mapping_free(mb_mapping);
    free(query);
    /* For RTU */
    modbus_close(ctx);
    modbus_free(ctx);

    return 0;
}

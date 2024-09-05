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

int main(int argc, char *argv[])
{
    int s = -1;
    modbus_t *ctx;
    modbus_mapping_t *mb_mapping;
    int rc;
    int i;
    uint8_t *query;
    int header_length;
    char *ip_or_device;

 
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

    /* Examples from PI_MODBUS_300.pdf.
       Only the read-only input values are assigned. */

    /* Initialize input values that's can be only done server side. */
    modbus_set_bits_from_bytes(
        mb_mapping->tab_input_bits, 0, UT_INPUT_BITS_NB, UT_INPUT_BITS_TAB);

    /* Initialize values of INPUT REGISTERS */
    for (i = 0; i < UT_INPUT_REGISTERS_NB; i++) {
        mb_mapping->tab_input_registers[i] = UT_INPUT_REGISTERS_TAB[i];
    }

    printf("Listening.....\n");
    s = modbus_tcp_listen(ctx, 10);
    //fcntl(s, F_SETFL, O_NONBLOCK);
    printf("Accepting.....\n");
    modbus_tcp_accept(ctx, &s);
    

    for (;;) {
        do {
            rc = modbus_receive(ctx, query);
            /* Filtered queries return 0 */
            printf("Receiving.....\n");
        } while (rc == 0);

        /* The connection is not closed on errors which require on reply such as
           bad CRC in RTU. */
        if (rc == -1 && errno != EMBBADCRC) {
            /* Quit */
            break;
        }
        printf("Reply....\n");
        rc = modbus_reply(ctx, query, rc, mb_mapping);
        if (rc == -1) {
            break;
        }
    }

    printf("Quit the loop: %s\n", modbus_strerror(errno));

    if (s != -1) {
        close(s);
    }
    modbus_mapping_free(mb_mapping);
    free(query);
    /* For RTU */
    modbus_close(ctx);
    modbus_free(ctx);

    return 0;
}

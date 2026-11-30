#ifndef UDS_H
#define UDS_H

#include <stdint.h>

#define UDS_MAX_DATA 64

#define UDS_DEFAULT_SESSION  0x01
#define UDS_EXTENDED_SESSION 0x03

typedef struct {
    uint8_t length;
    uint8_t data[UDS_MAX_DATA];
} UDS_Message;

void uds_init(void);
uint8_t uds_get_session(void);

int uds_process_request(
    const UDS_Message *request,
    UDS_Message *response
);

#endif

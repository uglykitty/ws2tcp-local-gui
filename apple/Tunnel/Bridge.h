#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

typedef struct Session Session;
Session *ws_packet_new(void);
void ws_packet_push(const Session *, const uint8_t *, size_t);
void ws_packet_stop(const Session *);
void ws_packet_free(Session *);
bool ws_packet_run(const Session *, const char *gateway, const char *credentials,
                   bool global, const uint8_t *dns, uint8_t family, uint32_t scope,
                   void *context, void (*ready)(void *),
                   bool (*write)(void *, const uint8_t *, size_t));
uint8_t ws_system_dns(uint8_t *bytes, uint32_t *scope);

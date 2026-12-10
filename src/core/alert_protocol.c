#include "alert_protocol.h"

#include <string.h>

AlertStatus alert_request_decode(const void *buffer, size_t length,
                                 AlertRequest *out)
{
    if (length != sizeof *out) {
        return ALERT_INVALID;
    }
    memcpy(out, buffer, sizeof *out);
    if (out->version != ALERT_PROTOCOL_VERSION || out->pid <= 0) {
        return ALERT_INVALID;
    }
    return ALERT_ACCEPTED;
}

const char *alert_status_text(int32_t status)
{
    switch (status) {
    case ALERT_ACCEPTED: return "alerta registrada";
    case ALERT_BELOW_THRESHOLD: return "el proceso no supera el umbral";
    case ALERT_PROCESS_GONE: return "el proceso ya no existe";
    case ALERT_RATE_LIMITED: return "alerta repetida; espera antes de reenviar";
    case ALERT_INVALID: return "solicitud inválida";
    default: return "respuesta desconocida";
    }
}

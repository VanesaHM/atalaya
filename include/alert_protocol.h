#ifndef ATALAYA_ALERT_PROTOCOL_H
#define ATALAYA_ALERT_PROTOCOL_H

#include <stddef.h>

#include "alert.h"

/* Valida tamaño exacto, versión y PID de un mensaje recibido y lo copia
 * en out. Devuelve ALERT_ACCEPTED si es válido o ALERT_INVALID si no. */
AlertStatus alert_request_decode(const void *buffer, size_t length,
                                 AlertRequest *out);

/* Texto legible de una respuesta, para la interfaz y los registros. */
const char *alert_status_text(int32_t status);

#endif

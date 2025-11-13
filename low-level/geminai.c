#include <stdio.h>
#include <string.h>

void final_output(char *out, size_t outlen) {
    int n = snprintf(out, outlen, "This is a function\n");
    if (n < 0) {
        // errore di formattazione
        if (outlen > 0) out[0] = '\0';
        return;
    }
    if ((size_t)n >= outlen) {
        // output troncato: 'out' contiene i primi outlen-1 caratteri e termina con '\0'
        // puoi gestire la troncatura qui (log, realloc, ecc.)
        //outlen è la capacità (in byte) del buffer. snprintf non la “prende” da nessuna parte internamente — la deve fornire il chiamante.
        //esempio: final_output(buf, sizeof(buf));
    }
    // ora 'out' contiene la stringa terminata con '\0'
}
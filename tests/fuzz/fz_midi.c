#include <stdint.h>
#include <stdio.h>
#include <unistd.h>
#include "engine.h"
#include "midi_import.h"
int LLVMFuzzerTestOneInput(const uint8_t *d, size_t n)
{
    static Project p;
    char path[64], msg[96]; snprintf(path, sizeof path, "/tmp/fzm_%d.mid", getpid());
    FILE *f = fopen(path, "wb"); fwrite(d, 1, n, f); fclose(f);
    engine_default_project(&p);
    midi_import(&p, path, NULL, msg, sizeof msg);
    return 0;
}

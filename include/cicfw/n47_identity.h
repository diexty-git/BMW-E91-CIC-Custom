#ifndef CICFW_N47_IDENTITY_H
#define CICFW_N47_IDENTITY_H
#include "cicfw/diag.h"

enum {
    CICFW_N47_INVALID = -1,
    CICFW_N47_UNRELATED = 0,
    CICFW_N47_IDENTITY = 1,
    CICFW_N47_NEGATIVE = 2,
    CICFW_N47_PENDING = 3
};

/* Only classify the candidate KWP identification reply. The payload is
 * opaque: a positive response does not establish N47 compatibility.
 * No I/O, no allocation, no automatic retries. */
static int cicfw_n47_identity_classify(const CicFwDiagFrame *f)
{
    if (!f || f->size == 0 || f->size > CICFW_DIAG_MAX)
        return CICFW_N47_INVALID;
    if (f->source != 0x12u || f->target != 0xf7u)
        return CICFW_N47_UNRELATED;
    if (f->bytes[0] == 0x5au) {
        if (f->size < 3u) return CICFW_N47_INVALID;
        return f->bytes[1] == 0x80u ? CICFW_N47_IDENTITY : CICFW_N47_UNRELATED;
    }
    if (f->bytes[0] == 0x7fu) {
        if (f->size != 3u) return CICFW_N47_INVALID;
        if (f->bytes[1] != 0x1au) return CICFW_N47_UNRELATED;
        return f->bytes[2] == 0x78u ? CICFW_N47_PENDING : CICFW_N47_NEGATIVE;
    }
    return CICFW_N47_UNRELATED;
}
#endif

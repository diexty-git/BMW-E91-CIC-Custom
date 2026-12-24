#ifndef CICFW_N47_POLICY_H
#define CICFW_N47_POLICY_H

/* Experimental identity-only policy. No I/O and no runtime integration.
 * The route and request are candidates, not validated N47 compatibility.
 * All other targets, testers, lengths and services are denied. */
static int cicfw_n47_identity_allowed(unsigned tester, unsigned target,
                                     const unsigned char *req, unsigned size)
{
    return req != 0 && tester == 0xf7u && target == 0x12u &&
           size == 2u && req[0] == 0x1au && req[1] == 0x80u;
}

#endif

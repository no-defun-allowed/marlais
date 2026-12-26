#ifndef MARLAIS_GMP_H
#define MARLAIS_GMP_H

#include <marlais/common.h>

#ifdef MARLAIS_ENABLE_GMP

#include <marlais/gmp/mini-gmp.h>

struct marlais_biginteger {
  marlais_header_t header;
  mpz_t mpz;
};

#define MPZVAL(obj) (((struct marlais_biginteger *)obj)->mpz)

/* Initialize gmp for use with marlais */
extern void marlais_initialize_gmp(void);
/* Register gmp primitives */
extern void marlais_register_gmp(void);

/* Make an <big-integer> */
extern Object marlais_make_mpz_from_number(Object value);
/* Make an <big-integer> from a byte string */
extern Object marlais_make_mpz_from_string(const char *str, int base);

#endif /* MARLAIS_ENABLE_GMP */

#endif /* !MARLAIS_GMP_H */

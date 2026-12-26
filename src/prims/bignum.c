
#include <marlais/object/bignum.h>

#include <marlais/core/env.h>
#include <marlais/object/prim.h>

#include "../vendor/mini-gmp/mini-gmp.c"

/* Internal functions */

/* Allocation wrappers for GMP memory management */
static void *gmp_gc_alloc (size_t size);
static void *gmp_gc_realloc (void *obj, size_t old_size, size_t new_size);
static void  gmp_gc_free (void *obj, size_t old_size);

/* Primitives */

/* Declaration macros (matching definition macros in implementation) */
#define DECLARE_UNARY(_mtype, _name)                                \
  static Object prim_ ## _mtype ## _ ## _name (Object a);           \
  static Object prim_ ## _mtype ## _ ## _name ## _bang (Object res, Object a);
#define DECLARE_BINARY(_mtype, _name)                               \
  static Object prim_ ## _mtype ## _ ## _name (Object a, Object b); \
  static Object prim_ ## _mtype ## _ ## _name ## _bang (Object res, Object a, Object b);
#define DECLARE_DIVIDE(_mtype, _name)                               \
  static Object prim_ ## _mtype ## _ ## _name (Object a, Object b); \
  static Object prim_ ## _mtype ## _ ## _name ## _bang (Object q, Object r, Object a, Object b);
#define DECLARE_PREDICATE(_mtype, _name)                        \
  static Object prim_ ## _mtype ## _ ## _name ## _p (Object a);
#define DECLARE_COMPARE(_mtype)                                     \
  static Object prim_ ## _mtype ## _lessthan (Object a, Object b);  \
  static Object prim_ ## _mtype ## _equal (Object a, Object b);

/* Primitives on <big-integer> */
static Object prim_string_to_mpz(Object str, Object base);
static Object prim_mpz_set_bang(Object obj, Object value);
DECLARE_COMPARE(mpz);
DECLARE_PREDICATE(mpz, zero);
DECLARE_PREDICATE(mpz, positive);
DECLARE_PREDICATE(mpz, negative);
DECLARE_PREDICATE(mpz, odd);
DECLARE_PREDICATE(mpz, even);
DECLARE_BINARY(mpz, add);
DECLARE_BINARY(mpz, sub);
DECLARE_BINARY(mpz, mul);
DECLARE_BINARY(mpz, cdiv_q);
DECLARE_BINARY(mpz, cdiv_r);
DECLARE_DIVIDE(mpz, cdiv_qr);
DECLARE_BINARY(mpz, fdiv_q);
DECLARE_BINARY(mpz, fdiv_r);
DECLARE_DIVIDE(mpz, fdiv_qr);
DECLARE_BINARY(mpz, tdiv_q);
DECLARE_BINARY(mpz, tdiv_r);
DECLARE_DIVIDE(mpz, tdiv_qr);
DECLARE_UNARY(mpz, neg);
DECLARE_UNARY(mpz, abs);
DECLARE_UNARY(mpz, com);
DECLARE_BINARY(mpz, and);
DECLARE_BINARY(mpz, ior);
DECLARE_BINARY(mpz, xor);
/* the following primitives have no bang variant */
static Object prim_mpz_gcdext(Object a, Object b);
static Object prim_mpz_popcount(Object a);

/* We no longer need the declaration macros */
#undef DECLARE_UNARY
#undef DECLARE_BINARY
#undef DECLARE_PREDICATE
#undef DECLARE_COMPARE

/* Our table of primitives */
static struct primitive gmp_prims[] =
{
  /* <big-integer> */

  {"%number->mpz", prim_1, marlais_make_mpz_from_number},
  {"%string->mpz", prim_2, prim_string_to_mpz},

  {"%mpz<", prim_2, prim_mpz_lessthan},
  {"%mpz=", prim_2, prim_mpz_equal},

  {"%mpz-zero?", prim_1, prim_mpz_zero_p},
  {"%mpz-positive?", prim_1, prim_mpz_positive_p},
  {"%mpz-negative?", prim_1, prim_mpz_negative_p},
  {"%mpz-odd?", prim_1, prim_mpz_odd_p},
  {"%mpz-even?", prim_1, prim_mpz_even_p},

  {"%mpz-abs", prim_1, prim_mpz_abs},
  {"%mpz-neg", prim_1, prim_mpz_neg},

  {"%mpz-add", prim_2, prim_mpz_add},
  {"%mpz-sub", prim_2, prim_mpz_sub},
  {"%mpz-mul", prim_2, prim_mpz_mul},

  {"%mpz-cdiv-q", prim_2, prim_mpz_cdiv_q},
  {"%mpz-cdiv-r", prim_2, prim_mpz_cdiv_r},
  {"%mpz-cdiv-qr", prim_2, prim_mpz_cdiv_qr},
  {"%mpz-fdiv-q", prim_2, prim_mpz_fdiv_q},
  {"%mpz-fdiv-r", prim_2, prim_mpz_fdiv_r},
  {"%mpz-fdiv-qr", prim_2, prim_mpz_fdiv_qr},
  {"%mpz-tdiv-q", prim_2, prim_mpz_tdiv_q},
  {"%mpz-tdiv-r", prim_2, prim_mpz_tdiv_r},
  {"%mpz-tdiv-qr", prim_2, prim_mpz_tdiv_qr},

  {"%mpz-com", prim_1, prim_mpz_com},
  {"%mpz-and", prim_2, prim_mpz_and},
  {"%mpz-ior", prim_2, prim_mpz_ior},
  {"%mpz-xor", prim_2, prim_mpz_xor},

  {"%mpz-popcount", prim_1, prim_mpz_popcount},

  {"%mpz-set!", prim_2, prim_mpz_set_bang},

  {"%mpz-abs!", prim_2, prim_mpz_abs_bang},
  {"%mpz-neg!", prim_2, prim_mpz_neg_bang},

  {"%mpz-add!", prim_3, prim_mpz_add_bang},
  {"%mpz-sub!", prim_3, prim_mpz_sub_bang},
  {"%mpz-mul!", prim_3, prim_mpz_mul_bang},

  {"%mpz-cdiv-q!", prim_3, prim_mpz_cdiv_q_bang},
  {"%mpz-cdiv-r!", prim_3, prim_mpz_cdiv_r_bang},
  {"%mpz-cdiv-qr!", prim_4, prim_mpz_cdiv_qr_bang},
  {"%mpz-fdiv-q!", prim_3, prim_mpz_fdiv_q_bang},
  {"%mpz-fdiv-r!", prim_3, prim_mpz_fdiv_r_bang},
  {"%mpz-fdiv-qr!", prim_4, prim_mpz_fdiv_qr_bang},
  {"%mpz-tdiv-q!", prim_3, prim_mpz_tdiv_q_bang},
  {"%mpz-tdiv-r!", prim_3, prim_mpz_tdiv_r_bang},
  {"%mpz-tdiv-qr!", prim_4, prim_mpz_tdiv_qr_bang},

  {"%mpz-com!", prim_2, prim_mpz_com_bang},
  {"%mpz-and!", prim_3, prim_mpz_and_bang},
  {"%mpz-ior!", prim_3, prim_mpz_ior_bang},
  {"%mpz-xor!", prim_3, prim_mpz_xor_bang},
};

/* Exported functions */

void
marlais_initialize_gmp (void)
{
  /* set memory management functions */
  mp_set_memory_functions(gmp_gc_alloc,
                          gmp_gc_realloc,
                          gmp_gc_free);
}

void
marlais_register_gmp (void)
{
  int num = sizeof (gmp_prims) / sizeof (struct primitive);
  marlais_register_prims (num, gmp_prims);
}

Object
marlais_make_mpz_from_number(Object value)
{
  Object res;

  res = marlais_allocate_object(BigInteger, sizeof(struct marlais_biginteger));

  mpz_init (MPZVAL(res));
  prim_mpz_set_bang(res, value);

  return res;
}

Object
marlais_make_mpz_from_string(const char *str, int base)
{
  Object res;

  res = marlais_allocate_object(BigInteger, sizeof(struct marlais_biginteger));

  mpz_init (MPZVAL(res));
  mpz_set_str(MPZVAL(res), str, base);

  return res;
}

/* Internal functions */

static void *
gmp_gc_alloc (size_t size) {
  return marlais_malloc_general(size);
}

static void *
gmp_gc_realloc (void *obj, size_t old_size, size_t new_size) {
  return marlais_realloc_general(obj, new_size);
}

static void
gmp_gc_free (void *obj, size_t old_size) {
  marlais_free(obj);
}

/* Primitives */

static Object
prim_string_to_mpz(Object str, Object base)
{
  return marlais_make_mpz_from_string(BYTESTRVAL(str), marlais_get_int(base));
}

static Object
prim_mpz_set_bang(Object obj, Object value)
{
  if (marlais_is_integer_p(value)) {
    mpz_set_si (MPZVAL(obj), marlais_get_int(value));
  } else if (marlais_is_sfloat_p(value)) {
    mpz_set_d (MPZVAL(obj), SFLOATVAL(value));
  } else if (marlais_is_dfloat_p(value)) {
    mpz_set_d (MPZVAL(obj), DFLOATVAL(value));
  } else if (marlais_is_mpz_p(value)) {
    mpz_set (MPZVAL(obj), MPZVAL(value));
  } else {
    marlais_fatal("%mpz-set!: Wrong second argument", value, NULL);
  }
  return value;
}

/* Internal type aliases */

typedef struct marlais_biginteger mpz_obj;

/* Primitive definition macros */

#define DEFINE_COMPARE_MP_MP(_mt, _dt, _mp, _mg)                        \
  static Object prim_ ## _mt ## _lessthan (Object a, Object b) {        \
    bool res;                                                           \
    if (!_mp(a)) {                                                      \
      marlais_fatal("%" #_mt "<: Wrong first argument", NULL);          \
    }                                                                   \
    if (!_mp(b)) {                                                      \
      marlais_fatal("%" #_mt "<: Wrong second argument", NULL);         \
    }                                                                   \
    res = (_mt ## _cmp (_mg(a), _mg(b)) < 0);                           \
    return marlais_make_boolean(res);                                   \
  }                                                                     \
  static Object prim_ ## _mt ## _equal (Object a, Object b) {           \
    bool res;                                                           \
    if (!_mp(a)) {                                                      \
      marlais_fatal("%" #_mt "=: Wrong first argument", NULL);          \
    }                                                                   \
    if (!_mp(b)) {                                                      \
      marlais_fatal("%" #_mt "=: Wrong second argument", NULL);         \
    }                                                                   \
    res = (_mt ## _cmp (_mg(a), _mg(b)) == 0);                          \
    return marlais_make_boolean(res);                                   \
  }

#define DEFINE_UNARY_MP(_mt, _dt, _mp, _mg, _op)                        \
  static Object prim_ ## _mt ## _ ## _op ## _bang (Object res, Object a) { \
    /* check */                                                         \
    if (!_mp(a)) {                                                      \
      marlais_fatal("%" #_mt "-" #_op ": Wrong arguments", NULL);       \
    }                                                                   \
    /* operate */                                                       \
    _mt ## _ ## _op (_mg(res), _mg(a));                                 \
    /* return */                                                        \
    return res;                                                         \
  }                                                                     \
  static Object prim_ ## _mt ## _ ## _op (Object a) {                   \
    Object res;                                                         \
    /* allocate */                                                      \
    res = marlais_allocate_object(_dt, sizeof(_mt ## _obj));            \
    /* initialize */                                                    \
    _mt ## _init (_mg(res));                                            \
    /* operate and return */                                            \
    return prim_ ## _mt ## _ ## _op ## _bang (res, a);                  \
  }

#define DEFINE_BINARY_MP_MP(_mt, _dt, _mp, _mg, _op)                    \
  static Object prim_ ## _mt ## _ ## _op ## _bang (Object res, Object a, Object b) { \
    /* check */                                                         \
    if (!_mp(a)) {                                                      \
      marlais_fatal("%" #_mt "-" #_op ": Wrong arguments", NULL);       \
    }                                                                   \
    if (!_mp(b)) {                                                      \
      marlais_fatal("%" #_mt "-" #_op ": Wrong arguments", NULL);       \
    }                                                                   \
    /* operate */                                                       \
    _mt ## _ ## _op (_mg(res), _mg(a), _mg(b));                         \
    /* return */                                                        \
    return res;                                                         \
  }                                                                     \
  static Object prim_ ## _mt ## _ ## _op (Object a, Object b) {         \
    Object res;                                                         \
    /* allocate */                                                      \
    res = marlais_allocate_object(_dt, sizeof(_mt ## _obj));            \
    /* initialize */                                                    \
    _mt ## _init (_mg(res));                                            \
    /* operate and return */                                            \
    return prim_ ## _mt ## _ ## _op ## _bang (res, a, b);               \
  }

#define DEFINE_BINARY_MP_UI(_mt, _dt, _mp, _mg, _op)                    \
  static Object prim_ ## _mt ## _ ## _op ## _bang (Object res, Object a, Object b) { \
    /* check */                                                         \
    if (!_mp(a)) {                                                      \
      marlais_fatal("%" #_mt "-" #_op ": Wrong arguments", NULL);       \
    }                                                                   \
    if (!marlais_uint_p(b)) {                                           \
      marlais_fatal("%" #_mt "-" #_op ": Wrong arguments", NULL);       \
    }                                                                   \
    /* operate */                                                       \
    _mt ## _ ## _op ## _ui (_mg(res), _mg(a), marlais_get_uint(b));     \
    /* return */                                                        \
    return res;                                                         \
  }                                                                     \
  static Object prim_ ## _mt ## _ ## _op (Object a, Object b) {         \
    Object res;                                                         \
    /* allocate */                                                      \
    res = marlais_allocate_object(_dt, sizeof(_mt ## _obj));            \
    /* initialize */                                                    \
    _mt ## _init (_mg(res));                                            \
    /* operate and return */                                            \
    return prim_ ## _mt ## _ ## _op ## _bang (res, a, b);               \
  }

#define DEFINE_BINARY_MP_MPUI_COM(_mt, _dt, _mp, _mg, _op)              \
  static Object prim_ ## _mt ## _ ## _op ## _bang (Object res, Object a, Object b) { \
    Object m, i;                                                        \
    /* commutate */                                                     \
    if (_mp(a)) {                                                       \
      m = a;                                                            \
      i = b;                                                            \
    } else if (_mp(b)) {                                                \
      m = b;                                                            \
      i = a;                                                            \
    } else {                                                            \
      marlais_fatal("%" #_mt "-" #_op ": Wrong arguments", NULL);       \
    }                                                                   \
    /* operate */                                                       \
    if (_mp(i)) {                                                       \
      _mt ## _ ## _op (_mg(res), _mg(m), _mg(i));                       \
    } else if (marlais_uint_p(i)) {                                     \
      _mt ## _ ## _op ## _ui (_mg(res), _mg(m), marlais_get_uint(i));   \
    } else {                                                            \
      marlais_fatal("%" #_mt "-" #_op ": Wrong arguments", NULL);       \
    }                                                                   \
    /* return */                                                        \
    return res;                                                         \
  }                                                                     \
  static Object prim_ ## _mt ## _ ## _op (Object a, Object b) {         \
    Object res, m, i;                                                   \
    /* allocate */                                                      \
    res = marlais_allocate_object(_dt, sizeof(_mt ## _obj));            \
    /* initialize */                                                    \
    _mt ## _init (_mg(res));                                            \
    /* operate and return */                                            \
    return prim_ ## _mt ## _ ## _op ## _bang (res, a, b);               \
  }

#define DEFINE_BINARY_MP_MPUI(_mt, _dt, _mp, _mg, _op)                  \
  static Object prim_ ## _mt ## _ ## _op ## _bang (Object res, Object a, Object b) { \
    /* check */                                                         \
    if (!_mp(a)) {                                                      \
      marlais_fatal("%" #_mt "-" #_op ": Wrong arguments", NULL);       \
    }                                                                   \
    /* operate */                                                       \
    if (_mp(b)) {                                                       \
      _mt ## _ ## _op (_mg(res), _mg(a), _mg(b));                       \
    } else if (marlais_uint_p(b)) {                                     \
      _mt ## _ ## _op ## _ui (_mg(res), _mg(a), marlais_get_uint(b));   \
    } else {                                                            \
      marlais_fatal("%" #_mt "-" #_op ": Wrong arguments", NULL);       \
    }                                                                   \
    /* return */                                                        \
    return res;                                                         \
  }                                                                     \
  static Object prim_ ## _mt ## _ ## _op (Object a, Object b) {         \
    Object res;                                                         \
    /* allocate */                                                      \
    res = marlais_allocate_object(_dt, sizeof(_mt ## _obj));            \
    /* initialize */                                                    \
    _mt ## _init (_mg(res));                                            \
    /* operate and return */                                            \
    return prim_ ## _mt ## _ ## _op ## _bang (res, a, b);               \
  }

#define DEFINE_BINARY_MPUI_MPUI(_mt, _dt, _mp, _mg, _op)                \
  static Object prim_ ## _mt ## _ ## _op ## _bang (Object res, Object a, Object b) { \
    /* operate */                                                       \
    if (_mp(a) && _mp(b)) {                                             \
      _mt ## _ ## _op (_mg(res), _mg(a), _mg(b));                       \
    } else if (_mp(a) && marlais_uint_p(b)) {                           \
      _mt ## _ ## _op ## _ui (_mg(res), _mg(a), marlais_get_uint(b));   \
    } else if (marlais_uint_p(a) && _mp(b)) {                           \
      _mt ## _ui_ ## _op (_mg(res), marlais_get_uint(a), _mg(b));       \
    } else {                                                            \
      marlais_fatal("%" #_mt "-" #_op ": Wrong arguments", NULL);       \
    }                                                                   \
    /* return */                                                        \
    return res;                                                         \
  }                                                                     \
  static Object prim_ ## _mt ## _ ## _op (Object a, Object b) {         \
    Object res;                                                         \
    /* allocate */                                                      \
    res = marlais_allocate_object(_dt, sizeof(_mt ## _obj));            \
    /* initialize */                                                    \
    _mt ## _init (_mg(res));                                            \
    /* operate and return */                                            \
    return prim_ ## _mt ## _ ## _op ## _bang (res, a, b);               \
  }

#define DEFINE_DIVIDE_MP_MPUI(_mt, _dt, _mp, _mg, _op)                  \
  static Object prim_ ## _mt ## _ ## _op ## _bang (Object q, Object r, Object a, Object b) { \
    /* operate */                                                       \
    if (_mp(a) && _mp(b)) {                                             \
      _mt ## _ ## _op (_mg(q), _mg(r), _mg(a), _mg(b));                 \
    } else if (_mp(a) && marlais_uint_p(b)) {                           \
      _mt ## _ ## _op ## _ui (_mg(q), _mg(r), _mg(a), marlais_get_uint(b)); \
    } else {                                                            \
      marlais_fatal("%" #_mt "-" #_op ": Wrong arguments", NULL);       \
    }                                                                   \
    /* return */                                                        \
    return marlais_values_args(2, q, r);                                \
  }                                                                     \
  static Object prim_ ## _mt ## _ ## _op (Object a, Object b) {         \
    Object q, r;                                                        \
    /* allocate */                                                      \
    q = marlais_allocate_object(_dt, sizeof(_mt ## _obj));              \
    r = marlais_allocate_object(_dt, sizeof(_mt ## _obj));              \
    /* initialize */                                                    \
    _mt ## _init (_mg(q));                                              \
    _mt ## _init (_mg(r));                                              \
    /* operate and return */                                            \
    return prim_ ## _mt ## _ ## _op ## _bang (q, r, a, b);              \
  }

/* Primitives on <big-integer> */

DEFINE_COMPARE_MP_MP(mpz, BigInteger, marlais_is_mpz_p, MPZVAL);
DEFINE_BINARY_MP_MPUI_COM(mpz, BigInteger, marlais_is_mpz_p, MPZVAL, add);
DEFINE_BINARY_MPUI_MPUI(mpz, BigInteger, marlais_is_mpz_p, MPZVAL, sub);
DEFINE_BINARY_MP_MPUI_COM(mpz, BigInteger, marlais_is_mpz_p, MPZVAL, mul);
DEFINE_BINARY_MP_MPUI(mpz, BigInteger, marlais_is_mpz_p, MPZVAL, cdiv_q);
DEFINE_BINARY_MP_MPUI(mpz, BigInteger, marlais_is_mpz_p, MPZVAL, cdiv_r);
DEFINE_DIVIDE_MP_MPUI(mpz, BigInteger, marlais_is_mpz_p, MPZVAL, cdiv_qr);
DEFINE_BINARY_MP_MPUI(mpz, BigInteger, marlais_is_mpz_p, MPZVAL, fdiv_q);
DEFINE_BINARY_MP_MPUI(mpz, BigInteger, marlais_is_mpz_p, MPZVAL, fdiv_r);
DEFINE_DIVIDE_MP_MPUI(mpz, BigInteger, marlais_is_mpz_p, MPZVAL, fdiv_qr);
DEFINE_BINARY_MP_MPUI(mpz, BigInteger, marlais_is_mpz_p, MPZVAL, tdiv_q);
DEFINE_BINARY_MP_MPUI(mpz, BigInteger, marlais_is_mpz_p, MPZVAL, tdiv_r);
DEFINE_DIVIDE_MP_MPUI(mpz, BigInteger, marlais_is_mpz_p, MPZVAL, tdiv_qr);
DEFINE_UNARY_MP(mpz, BigInteger, marlais_is_mpz_p, MPZVAL, neg);
DEFINE_UNARY_MP(mpz, BigInteger, marlais_is_mpz_p, MPZVAL, abs);
DEFINE_UNARY_MP(mpz, BigInteger, marlais_is_mpz_p, MPZVAL, com);
DEFINE_BINARY_MP_MP(mpz, BigInteger, marlais_is_mpz_p, MPZVAL, and);
DEFINE_BINARY_MP_MP(mpz, BigInteger, marlais_is_mpz_p, MPZVAL, ior);
DEFINE_BINARY_MP_MP(mpz, BigInteger, marlais_is_mpz_p, MPZVAL, xor);
DEFINE_BINARY_MP_MP(mpz, BigInteger, marlais_is_mpz_p, MPZVAL, gcd);
DEFINE_BINARY_MP_MPUI_COM(mpz, BigInteger, marlais_is_mpz_p, MPZVAL, lcm);

static Object
prim_mpz_zero_p (Object a)
{
  return marlais_make_boolean(marlais_is_mpz_p(a) && mpz_sgn(MPZVAL(a)) == 0);
}

static Object
prim_mpz_positive_p (Object a)
{
  return marlais_make_boolean(marlais_is_mpz_p(a) && mpz_sgn(MPZVAL(a)) > 0);
}

static Object
prim_mpz_negative_p (Object a)
{
  return marlais_make_boolean(marlais_is_mpz_p(a) && mpz_sgn(MPZVAL(a)) < 0);
}

static Object
prim_mpz_even_p (Object a)
{
  return marlais_make_boolean(marlais_is_mpz_p(a) && mpz_even_p(MPZVAL(a)));
}

static Object
prim_mpz_odd_p (Object a)
{
  return marlais_make_boolean(marlais_is_mpz_p(a) && mpz_odd_p(MPZVAL(a)));
}

static Object
prim_mpz_popcount(Object a)
{
  return marlais_make_integer(mpz_popcount(MPZVAL(a)));
}

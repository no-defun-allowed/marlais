/* load.c -- see COPYRIGHT for use */

#include <marlais/core/load.h>

#include <marlais/core/env.h>
#include <marlais/core/eval.h>
#include <marlais/core/print.h>
#include <marlais/parser/lexer.h>
#include <marlais/parser/parser.h>
#include <marlais/object/foreignptr.h>
#include <marlais/object/prim.h>

#include "lexer.gen.h"

/* Internal function declarations */

static FILE * open_file (Object filename);
static void close_file (FILE * fp);

/* Exported functions */

static Object
load_internal (FILE *fp)
{
    Object obj, res = MARLAIS_UNSPECIFIED;
    Object old_module;
    Object expr_list = MARLAIS_NIL;
    Object *expr_list_ptr;
    bool old_loading;

    /* save current states. */
    old_loading = marlais_loading;
    marlais_loading = true;
    old_module = marlais_get_current_module ();

    /*
     * Cons up the list of expressions in the file, then eval them.
     */

    expr_list_ptr = &expr_list;
    marlais_parser_prepare_stream (fp, 0);
    while ((obj = marlais_parse_object ()) && (obj != MARLAIS_EOF)) {
	*expr_list_ptr = marlais_cons (obj, MARLAIS_NIL);
	expr_list_ptr = &CDR (*expr_list_ptr);
    }

    close_file (fp);

    while (marlais_is_pair_p (expr_list)) {
	res = marlais_eval (CAR (expr_list));
	expr_list = CDR (expr_list);
    }

#ifdef NO_LOADING_LIBRARIES
    marlais_set_current_module (old_module);
#endif

    marlais_loading = old_loading;

    return (res);
}

Object
marlais_load (Object filename)
{
  Object res;
  FILE *old_yyin = marlais_yyin;

  FILE *fp = open_file (filename);
  res = load_internal (fp);
  if (old_yyin == stdin) {
    clearerr (stdin);
    fflush (stdin);
    marlais_yyrestart (stdin);
  }
  return res;
}

struct cpio_newc_header {
 char c_magic[6];
 char c_ino[8];
 char c_mode[8];
 char c_uid[8];
 char c_gid[8];
 char c_nlink[8];
 char c_mtime[8];
 char c_filesize[8];
 char c_devmajor[8];
 char c_devminor[8];
 char c_rdevmajor[8];
 char c_rdevminor[8];
 char c_namesize[8];
 char c_check[8];
};

Object
marlais_load_bundle (Object filename)
{
  FILE *fp = open_file (filename);
  for (;;) {
    /* Read the header. */
    struct cpio_newc_header header;
    size_t s = fread (&header, 1, sizeof (header), fp);
    if (s != sizeof (header))
      marlais_error ("load-bundle: couldn't read CPIO header", NULL);
    if (memcmp (header.c_magic, "070701", 6) != 0)
      marlais_error ("load-bundle: wrong magic number", NULL);
    uint32_t name_size, file_size;
    sscanf (header.c_namesize, "%08x", &name_size);
    sscanf (header.c_filesize, "%08x", &file_size);

    /* Read the file name. */
    /* + 1 for a zero-terminated string */
    char *name = malloc (name_size + 1);
    s = fread (name, 1, name_size, fp);
    if (s != name_size)
      marlais_error ("load-bundle: couldn't read file name", NULL);
    name[name_size] = '\0';
    if (strcmp (name, "TRAILER!!!") == 0) {
      free (name);
      break;
    }
    fprintf (stderr, "Loading bundled %s...\n", name);
    /* The header is padded such that the size of the header struct,
       the file name, and the padding in total are divisible by 4 bytes. */
    size_t modulo = (sizeof (header) + name_size) % 4;
    if (modulo > 0) fseek (fp, 4 - modulo, SEEK_CUR);
    free (name);

    /* Read the file contents. */
    char *buffer = malloc (file_size);
    s = fread (buffer, 1, file_size, fp);
    if (s != file_size)
      marlais_error ("load-bundle: couldn't read file contents", NULL);
    /* The file contents are also padded to 4 bytes. */
    if (file_size % 4 > 0) fseek (fp, 4 - (file_size % 4), SEEK_CUR);
    /* Make a file pointer */
    FILE *bundled = fmemopen(buffer, file_size, "r");
    marlais_loading_files = marlais_cons (marlais_make_foreign_ptr (bundled), marlais_loading_files);
    load_internal (bundled);
    free(buffer);
  }
  close_file (fp);
  return (MARLAIS_UNSPECIFIED);
}

void
marlais_close_open_files (void)
{
  while (marlais_is_pair_p (marlais_loading_files)) {
    fclose ((FILE *) FOREIGNPTR (CAR (marlais_loading_files)));
    marlais_loading_files = CDR (marlais_loading_files);
  }
}

/* Internal functions */

static FILE *
open_file (Object filename)
{
  char *str;
  FILE *fp;

  if (!marlais_is_bstring_p (filename)) {
    marlais_error ("load: argument must be a filename", filename, NULL);
  }
  str = BYTESTRVAL (filename);
  fprintf(stderr, "Loading %s...\n", str);
  fp = fopen (str, "r");
  if(!fp) {
    marlais_error ("load: cannot open file", filename, NULL);
  }
  marlais_loading_files = marlais_cons (marlais_make_foreign_ptr (fp), marlais_loading_files);
  return fp;
}

static void
close_file (FILE * fp)
{
  if ((FILE *) FOREIGNPTR (CAR (marlais_loading_files)) != fp) {
    marlais_error ("close-file called with bogus fp (BUG)", NULL);
  }
  fclose (fp);
  marlais_loading_files = CDR (marlais_loading_files);
}

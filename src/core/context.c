
#include <marlais/core/context.h>

#include <marlais/marlais.h>

#include <marlais/core/debug.h>
#include <marlais/core/gc.h>
#include <marlais/object/unicode.h>
#include <marlais/parser/lexer.h>
#include <marlais/parser/parser.h>

#define DYLAN_INIT_FILE "init.cpio"

static void marlais_initialize_symbols(void);
extern void marlais_register_core(void);

void
marlais_initialize (void)
{
  int err;
  jmp_buf errbuf;
  const char *dylan_init, *common_init;

  /* intialize garbage collector */
  marlais_initialize_gc ();

  /* initialize GMP memory management */
#ifdef MARLAIS_ENABLE_GMP
  marlais_initialize_gmp ();
#endif

  /* initialize ICU memory management */
#ifdef MARLAIS_ENABLE_ICU
  marlais_initialize_icu ();
#endif

  /* intialize core constants */
#ifdef MARLAIS_OBJECT_MODEL_BOXED
  marlais_true = marlais_allocate_object (True, sizeof (struct marlais_empty));
  marlais_false = marlais_allocate_object (False, sizeof (struct marlais_empty));
  marlais_nil = marlais_allocate_object (EmptyList, sizeof (struct marlais_empty));
  marlais_eof = marlais_allocate_object (EndOfFile, sizeof (struct marlais_empty));
  marlais_unspecified = marlais_allocate_object (UnspecifiedValue, sizeof (struct marlais_empty));
  marlais_uninitialized = marlais_allocate_object (UninitializedValue, sizeof (struct marlais_empty));
#endif

  /* initialize additional constants */
  marlais_default = marlais_cons (MARLAIS_FALSE, MARLAIS_FALSE);
  marlais_empty_string = marlais_make_bytestring ("");

  /* initialize interpreter state */
  marlais_results = MARLAIS_NIL;
  marlais_error_jump = NULL;
  marlais_tail_jump = NULL;
  marlais_loading = false;
  marlais_loading_files = MARLAIS_NIL;

  /* create core modules */
  all_symbol = marlais_make_name ("all");
  dylan_symbol = marlais_make_name ("dylan");
  dylan_user_symbol = marlais_make_name ("dylan-user");
  marlais_initialize_module();
  marlais_module_dylan = marlais_make_module (dylan_symbol);
  marlais_module_dylan_user = marlais_make_module (dylan_user_symbol);

  /* Switch to the dylan module */
  marlais_set_current_module (marlais_module_dylan);

  /* Export all bindings from dylan module */
  MODULE(marlais_get_current_module ())->exported_bindings = all_symbol;

  /* initialize the initial streams */
  marlais_initialize_stream ();

  /* initialize the debugger */
  marlais_initialize_debug ();

  /* initialize symbols */
  marlais_initialize_symbols ();

  /* initialize table of syntax operators and functions */
  marlais_initialize_syntax ();
  marlais_initialize_lexer ();

  /* initialize builtin classes */
  marlais_initialize_class ();

  /* export core constants */
  marlais_add_export (marlais_make_name ("%unspecified"),
                      MARLAIS_UNSPECIFIED,
                      1);
  marlais_add_export (marlais_make_name ("%uninitialized-slot-value"),
                      MARLAIS_UNINITIALIZED,
                      1);
  marlais_add_export (marlais_make_name ("%default-object"),
                      marlais_default,
                      1);

  /* determine default string and character classes */
#if defined(MARLAIS_STANDARD_CHARACTER_BYTE)
  marlais_standard_character_class = marlais_class_byte_character;
  marlais_standard_string_class = marlais_class_byte_string;
#elif defined(MARLAIS_STANDARD_CHARACTER_WIDE)
  marlais_standard_character_class = marlais_class_wide_character;
  marlais_standard_string_class = marlais_class_wide_string;
#elif defined(MARLAIS_STANDARD_CHARACTER_UNICODE)
  marlais_standard_character_class = marlais_class_unicode_character;
  marlais_standard_string_class = marlais_class_unicode_string;
#else
#error Unknown standard character class.
#endif

  /* export the standard character classes */
  marlais_add_export (marlais_make_name ("<standard-character>"), marlais_standard_character_class, 1);
  marlais_add_export (marlais_make_name ("<standard-string>"), marlais_standard_string_class, 1);

  /* initialize primitives */
  marlais_register_core ();
  marlais_register_module ();
  marlais_register_list ();
  marlais_register_class ();
  marlais_register_slot ();
  marlais_register_function ();
  marlais_register_integer ();
  marlais_register_float ();
  marlais_register_string ();
  marlais_register_bytevector ();
  marlais_register_vector ();
  marlais_register_error ();
  marlais_register_stream ();
  marlais_register_table ();
  marlais_register_character ();
  marlais_register_deque ();
  marlais_register_array ();
  marlais_register_sys ();
  marlais_register_gc ();

#ifdef MARLAIS_ENABLE_GMP
  marlais_register_gmp ();
#endif
#ifdef MARLAIS_ENABLE_ICU
  marlais_register_icu ();
#endif

  /* error catch for initialization code */
  err = setjmp (errbuf);
  if (err) {
    printf ("error in initialization code -- exiting.\n");
    exit (1);
  }
  marlais_error_jump = &errbuf;

  /* load init bundle */
  dylan_init = getenv ("MARLAIS_DYLAN_INIT");
  if(!dylan_init) {
    dylan_init = DYLAN_INIT_FILE;
  }
  marlais_load_bundle (marlais_make_bytestring (dylan_init));

  /* Switch to dylan-user */
  marlais_set_current_module (marlais_module_dylan_user);

  /* Export all bindings from the dylan-user module */
  MODULE(marlais_get_current_module ())->exported_bindings = all_symbol;

  /* Make dylan-user use dylan */
  marlais_use_module (dylan_symbol,
                      all_symbol,
                      MARLAIS_NIL,
                      marlais_empty_string,
                      MARLAIS_NIL,
                      all_symbol);
}

struct symbol_desc { Object *loc; char *name; };
static struct symbol_desc symbol_descs[] = {
  {&equal_symbol, "="},
  {&apply_symbol, "apply"},
  {&key_symbol, "#key"},
  {&keyword_symbol, "keyword"},
  {&required_symbol, "required"},
  {&allkeys_symbol, "#all-keys"},
  {&hash_rest_symbol, "#rest"},
  {&next_symbol, "#next"},
  {&values_symbol, "values"},
  {&hash_values_symbol, "#values"},
  {&quote_symbol, "quote"},
  {&unwind_symbol, "%unwind"},
  {&next_method_symbol, "next-method"},
  {&initialize_symbol, "initialize"},
  {&equal_hash_symbol, "=hash"},
  {&standard_input_symbol, "*standard-input*"},
  {&standard_output_symbol, "*standard-output*"},
  {&standard_error_symbol, "*standard-error*"},
  {&quasiquote_symbol, "quasiquote"},
  {&unquote_symbol, "unquote"},
  {&unquote_splicing_symbol, "unquote-splicing"},
  {&element_symbol, "element"},
  {&element_setter_symbol, "element-setter"},
  {&signal_symbol, "signal"},
  {&concatenate_symbol, "concatenate"},
  {&cond_symbol, "cond"},
  {&instance_symbol, "instance"},
  {&class_symbol, "class"},
  {&each_subclass_symbol, "each-subclass"},
  {&inherited_symbol, "inherited"},
  {&constant_symbol, "constant"},
  {&virtual_symbol, "virtual"},
  {&object_class_symbol, "object-class"},
  {&colon_equal_symbol, ":="},
  {&not_equal_symbol, "~="},
  {&not_equal_equal_symbol, "~=="},
  {&equal_equal_symbol, "=="},
  {&greater_equal_symbol, ">="},
  {&lesser_equal_symbol, "<="},
  {&or_symbol, "|"},
  {&and_symbol, "&"},
  {&greater_symbol, ">"},
  {&lesser_symbol, "<"},
  {&exponent_symbol, "^"},
  {&divides_symbol, "/"},
  {&times_symbol, "*"},
  {&minus_symbol, "-"},
  {&plus_symbol, "+"},
  {&not_symbol, "~"},
  {&seal_symbol, "seal"},
  {&set_bang_symbol, "set!"},
  {&singleton_symbol, "singleton"},
  {&sealed_symbol, "sealed"},
  {&open_symbol, "open"},
  {&negative_symbol, "negative"},
  {&list_symbol, "list"},
  {&pair_symbol, "pair"},
  {&to_symbol, "to"},
  {&above_symbol, "above"},
  {&below_symbol, "below"},
  {&by_symbol, "by"},
  {&forward_iteration_protocol_symbol, "forward-iteration-protocol"},
  {&plus_symbol, "+"},
  {&bind_symbol, "bind"},
  {&bind_exit_symbol, "bind-exit"},
  {&exit_symbol, "exit"},
  {&unwind_protect_symbol, "unwind-protect"},
  {&vals_symbol, "\"vals"},
  {&abstract_symbol, "abstract"},
  {&concrete_symbol, "concrete"},
  {&primary_symbol, "primary"},
  {&free_symbol, "free"},
  {&use_symbol, "use"},
  {&export_symbol, "export"},
  {&create_symbol, "create"},
  {&module_symbol, "module"},
  {&define_module_symbol, "define-module"},
  {&instance_slots_symbol, "%instance-slots"},
  {&class_slots_symbol, "%class-slots"},
  {&each_subclass_slots_symbol, "%each-subclass-slots"},
  {&x_symbol, "x"},
  {&define_test_symbol, "define-test"},
  {&test_symbol, "test"},
  {&aref_symbol, "aref"},
  {&print_symbol, "print-object"},
  {&princ_symbol, "object-princ"},
  {&obj_sym, "obj"},
  {&slot_val_sym, "slot-value"},
  {&set_slot_value_sym, "set-slot-value!"},
  {&val_sym, "val"},
  {&initial_state_sym, "initial-state"},
  {&next_state_sym, "next-state"},
  {&current_element_sym, "current-element"},
  /** dma -- I think these are classic syntax constructs */
  {&local_bind_symbol, "\"local-bind"},
  {&local_bind_rec_symbol, "\"local-bind-rec"},
  {&unbinding_begin_symbol, "\"unbinding-begin"},
  {&define_variable_symbol, "define-variable"},
  {&define_constant_symbol, "define-constant"},
  {&define_class_symbol, "define-class"},
  {&define_generic_function_symbol, "define-generic-function"},
  {&define_method_symbol, "define-method"},
  {&define_function_symbol, "define-function"},
};

static struct symbol_desc keyword_descs[] = {
  {&dynamism_keyword, "dynamism:"},
  {&range_keyword, "range:"},
  {&collection_keyword, "collection:"},
  {&getter_keyword, "getter:"},
  {&setter_keyword, "setter:"},
  {&modifiers_keyword, "modifiers:"},
  {&until_keyword, "until:"},
  {&while_keyword, "while:"},
  {&else_keyword, "else:"},
  {&type_keyword, "type:"},
  {&deferred_type_keyword, "deferred-type:"},
  {&init_value_keyword, "init-value:"},
  {&init_function_keyword, "init-function:"},
  {&init_keyword_keyword, "init-keyword:"},
  {&required_init_keyword_keyword, "required-init-keyword:"},
  {&allocation_keyword, "allocation:"},
  {&super_classes_keyword, "superclasses:"},
  {&slots_keyword, "slots:"},
  {&abstract_p_keyword, "abstract?:"},
  {&debug_name_keyword, "debug-name:"},
  {&size_keyword, "size:"},
  {&fill_keyword, "fill:"},
  {&dim_keyword, "dimensions:"},
  {&min_keyword, "min:"},
  {&max_keyword, "max:"},
  {&variable_keyword, "variable:"},
  {&module_keyword, "module:"},
  {&import_keyword, "import:"},
  {&exclude_keyword, "exclude:"},
  {&prefix_keyword, "prefix:"},
  {&rename_keyword, "rename:"},
  {&export_keyword, "export:"},
  };

static void
marlais_initialize_symbols(void)
{
  /* initialize symbols */
  for (unsigned int i = 0; i < sizeof (symbol_descs) / sizeof (struct symbol_desc); i++)
    *symbol_descs[i].loc = marlais_make_name(symbol_descs[i].name);
  /* initialize keywords */
  for (unsigned int i = 0; i < sizeof (keyword_descs) / sizeof (struct symbol_desc); i++)
    *keyword_descs[i].loc = marlais_make_symbol(keyword_descs[i].name);
}

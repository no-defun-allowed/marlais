module: dylan

// character.dylan
//
// Authors:
//   Brent Benson
//   Ingo Albrecht
//

// TODO  Could save memory by eliminating separate
//       primitives for each character type. They
//       could be combined using macro trickery
//       in character.c.

//
// Codepoint types
//

// We expect that codepoints always fit in small integers
define constant <codepoint> = <small-integer>;

// Byte codepoints are always the same
define constant <byte-codepoint> =
  limited (<integer>,
           min: $minimum-byte,
           max: $maximum-byte);

//
// Character comparison
//

define method \< (c1 :: <byte-character>, c2 :: <byte-character>)
  %character->integer(c1) < %character->integer(c2);
end method \<;

//
// Character coercion
//

// Between characters and integers

define method as (cc == <character>, ch :: <small-integer>)
  as(<standard-character>, ch)
end method as;

define method as (ic == <integer>, ch :: <byte-character>)
  %character->integer(ch);
end method as;

define method as (cc == <byte-character>, i :: <small-integer>)
  %integer->character(i);
end method as;

//
// Case conversion
//

// as-lowercase

define method as-lowercase(c :: <byte-character>)
  %character-to-lowercase(c);
end method as-lowercase;

// as-uppercase

define method as-uppercase(c :: <byte-character>)
  %character-to-uppercase(c);
end method as-uppercase;

//
// Character predicates
//

// alphabetic?

define method alphabetic? (c :: <byte-character>)
  %character-alphabetic?(c);
end method alphabetic?;

// alphanumeric?

define method alphanumeric? (c :: <byte-character>)
  %character-alphanumeric?(c);
end method alphanumeric?;

// control?

define method control? (c :: <byte-character>)
  %character-control?(c);
end method control?;

// graphic?

define method graphic? (c :: <byte-character>)
  %character-graphic?(c);
end method graphic?;

// printable?

define method printable? (c :: <byte-character>)
  %character-printable?(c);
end method printable?;

// punctuation?

define method punctuation? (c :: <byte-character>)
  %character-punctuation?(c);
end method punctuation?;

// whitespace?

define method whitespace? (c :: <byte-character>)
  %character-whitespace?(c);
end method whitespace?;

// decimal?

define method decimal? (c :: <byte-character>)
  %character-decimal?(c);
end method decimal?;

// hexadecimal?

define method hexadecimal? (c :: <byte-character>)
  %character-hexadecimal?(c);
end method hexadecimal?;

// lowercase?

define method lowercase? (c :: <byte-character>)
  %character-lowercase?(c);
end method lowercase?;

// uppercase?

define method uppercase? (c :: <byte-character>)
  %character-uppercase?(c);
end method uppercase?;

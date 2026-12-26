module: dylan

//
// string.dylan
//
// Authors:
//

//
// Generic methods
//

define method concatenate (s :: <string>, #rest more-strings)
 => (cs :: <string>);
  apply (concatenate-as, object-class(s), s, more-strings);
end method concatenate;

define method concatenate-as (c :: subclass(<string>), s :: <string>, #rest more-strings)
 => (cs :: <string>);
  apply (concatenate-as, c, as(c, s), more-strings);
end method concatenate-as;

//
// Methods on <byte-string>
//

define method size (s :: <byte-string>)
  %string-size(s);
end method size;

define method element-type (s :: <byte-string>)
 => (type :: <type>);
  <byte-character>
end method;

define method element (s :: <byte-string>, i :: <small-integer>,
		       #key default = %default-object)
  %string-element(s, i, default);
end method element;

define method element-setter (c :: <byte-character>,
			      s :: <byte-string>,
			      i :: <small-integer>)
  %string-element-setter (s, i, c);
end method element-setter;

define method concatenate-as (c == <byte-string>, s :: <byte-string>, #rest more-strings)
  if (empty? (more-strings))
    s
  else
    let n = as(<byte-string>, more-strings.head);
    let p = %string-append2(s, n);
    apply (concatenate-as, c, p, more-strings.tail);
  end if;
end method concatenate-as;

// XXX what is this for?
//define method as (ic == <integer>, s :: <string>)
//  let zero = as(<integer>, '0');
//  let total = 0;
//  local method accumulate (ch :: <character>)
//    total := 10 * total + (as(<small-integer>, ch) - zero);
//  end method;
//  do(accumulate, s);
//  total
//end method as;

//
// Iteration protocol - part specific to <byte-string>
//

define method current-element (s :: <byte-string>, state :: <integer-state>)
  %string-element(s, state, %default-object);
end method current-element;

define method current-element-setter (obj,
				      s :: <byte-string>,
				      state :: <integer-state>)
  %string-element-setter(s, state, obj);
end method current-element-setter;

//
// Comparisons
//

define method \< (s1 :: <byte-string>, s2 :: <byte-string>)
  %string<(s1, s2);
end method \<;

define method \= (s1 :: <byte-string>, s2 :: <byte-string>)
  %string=(s1, s2);
end method \=;

//
// Case conversion
//

define method as-lowercase(s :: <byte-string>)
  %string-as-lowercase(s);
end method;

define method as-lowercase!(s :: <byte-string>)
  %string-as-lowercase!(s);
end method;

define method as-uppercase(s :: <byte-string>)
  %string-as-uppercase(s);
end method;

define method as-uppercase!(s :: <byte-string>)
  %string-as-uppercase!(s);
end method;

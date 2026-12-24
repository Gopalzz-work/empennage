# Style values are token names and floats

A style must be a constant struct in MSVC, GCC and Clang (ADR-0002), it must follow a theme change, and the compiler must reject a wrong kind of value. Thus:

- A color is a name, not an RGB value. `EMP_PRIMARY` (a design token) and `EMP_BLUE_500` (a palette color) have the same type. The style module finds the RGB value when it applies the style.
- Each kind of token is a struct with its own member name, and each name is a brace initializer, for example `{.color = EMP_PALETTE_BLUE + 5}`. A color in a spacing field then has no matching member, which is an error in all three compilers.
- Each number field is a `float`. One value, `EMP_ZERO`, forces 0 in all of them, and special numbers mean "full size" or "size of the content".

## Considered Options

- **RGB values in the color names**: a theme change cannot find which token a widget used. Rejected.
- **Compound literals, such as `(emp_color_t){...}`**: they also work in an assignment. Rejected because C11 does not permit them in the initializer of a static struct, and MSVC obeys that rule.
- **Constant color objects and pointers to them**: they work everywhere in C. Rejected because a custom color in a function would point to memory that is not valid later.
- **A struct type for numbers**: the compiler would also find `EMP_FULL` in a padding field. Rejected because `.pad = 4` would then need a macro.

## Consequences

- In an assignment, an app writes the type before the name: `color = (emp_color_t)EMP_BLUE_500`.
- MSVC gives no warning for `.bg = 4`. The token numbers start at 1001, thus the style module finds this mistake while the program runs. GCC and Clang report it.
- A size keyword in a different number field is an error only while the program runs.
- A style is about 3 KB of constant data.

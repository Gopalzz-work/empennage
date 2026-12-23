# Styles are C structs with designated initializers

Tailwind CSS uses class strings, such as `"flex p-4"`. An Empennage style is a `const` C struct with one named field for each property, and it keeps the Tailwind scales and color names. The compiler then finds a wrong field name or a value of the wrong kind, and the program does not parse style text while it runs.

## Considered Options

- **Class strings**: familiar to Tailwind users. Rejected because mistakes appear only while the program runs.
- **A list of utility macros**: closer to Tailwind. Rejected because a test with GCC and Clang showed that a color used as a gap compiles with no warning.

## Consequences

- Developers cannot copy a Tailwind class string into C code without a change.
- A field that is not set is 0, so a style needs a special value to force 0 over another style.

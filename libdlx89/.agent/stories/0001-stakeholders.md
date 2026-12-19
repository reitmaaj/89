# Stakeholders

## Tool author embedding DLX

AS a developer of a Datalog tool
I WANT a small C89 library that reads and writes DLX and rejects invalid
documents
SO THAT my tool can exchange programs with unrelated tools byte-for-byte.

## Standard author

AS the author of the DLX interchange specification
I WANT a reference-quality implementation with an independent test oracle
SO THAT the format's acceptance rules are exercised independently of any one
parser.

## Downstream consumer

AS a consumer of DLX programs
I WANT every valid program to have exactly one canonical spelling and to
round-trip unchanged
SO THAT hashing or diffing documents is stable.

## Maintainer

AS the maintainer
I WANT the library to build clean under the green profile and to prove memory
safety under sanitizers and allocation-failure injection
SO THAT changes stay safe on every platform.

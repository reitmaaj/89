#!/usr/bin/env python3
"""Generate the checked-in DLX 1 conformance corpus.

Running this file rewrites test/conformance/{valid,invalid,canonical}. The
corpus is deterministic so it can be regenerated and diffed. It is portable:
the fixtures depend only on the DLX specification, not on this implementation.
"""

import os

HERE = os.path.dirname(os.path.abspath(__file__))

VALID = []
INVALID = []
CANONICAL = []


def valid(name, text):
    VALID.append((name, text.encode("utf-8")))


def invalid(name, data, status):
    if isinstance(data, str):
        data = data.encode("utf-8")
    INVALID.append((name, data, status))


def canon(name, src, expected):
    CANONICAL.append((name, src.encode("utf-8"), expected.encode("utf-8")))


# ---- documents ----------------------------------------------------------------
valid("doc-empty", "")
valid("doc-newline", "\n")
valid("doc-blank", "   \n\t\r\n")
valid("doc-one-fact", "ready().")
valid("doc-one-fact-nolf", "ready().")
valid("doc-two-facts", "p().\nq().\n")
valid("doc-crlf", "p().\r\nq().\r\n")
valid("doc-spaces", "  p()  .  \n")
valid("doc-no-trailing-newline", "p().\nq().")

# ---- facts: ground ------------------------------------------------------------
valid("fact-nullary", "ready().")
valid("fact-string", 'person("alice").')
valid("fact-int-zero", "number(0).")
valid("fact-int-neg", "number(-42).")
valid("fact-pair", 'pair("alice", 42).')
valid("fact-empty-string", 'empty("").')
valid("fact-mixed", 'p("x", 1, -2, "y").')
valid("fact-unicode-string", "\u6771\u4eac(\"\u6771\u4eac\").")
valid("fact-unicode-name", "\u03b3\u03bf\u03bd\u03ad\u03b1\u03c2(\"a\").")
valid("fact-cyrillic", '\u0440\u043e\u0434\u0438\u0442\u0435\u043b\u044c("a").')
valid("fact-cjk", '\u7956\u5148("\u7532").')

for value in ["0", "1", "9", "10", "42", "-1", "-9", "-987", "100",
              "999999999999999999999999999999999999999999"]:
    valid("int-%s" % value.replace("-", "n"), "n(%s)." % value)

# ---- strings ------------------------------------------------------------------
string_bodies = [
    "",
    "a",
    " ",
    "caf\\u{e9}",
    "\u00e9",
    "\u6771\u4eac",
    "\\\"",
    "\\\\",
    "\\n",
    "\\r",
    "\\t",
    "\\u{0}",
    "\\u{7f}",
    "\\u{80}",
    "\\u{10ffff}",
    "a\\nb",
    "a\\rb",
    "a\\tb",
    "\\u{61}b",
    "#",
    "//",
    "/* */",
    "%",
    ";",
    "--",
]
for i, body in enumerate(string_bodies):
    valid("str-%02d" % i, 's("%s").' % body)

# ---- identifiers and name collisions ------------------------------------------
valid("ident-ascii", "abc().")
valid("ident-digits", "a1b2().")
valid("ident-greek", "\u03c0().")
valid("ident-hangul", "\uac01().")
valid("ident-dev", "\u0915().")
valid("collision-var-pred", "p(p) :- q(p).")
valid("collision-edge", "edge(edge, edge) :- edge_source(edge).")
valid("collision-red", 'red(red) :- color(red, "red").')
valid("collision-ready", "ready(ready) :- ready(), source(ready).")

# ---- rules and safety ---------------------------------------------------------
valid("rule-simple", "p(x) :- q(x).")
valid("rule-extra-body-var", "p(x) :- q(x, y).")
valid("rule-swap", "p(x, y) :- q(y, x).")
valid("rule-singleton", "has_parent(x) :- parent(x, y).")
valid("rule-nullary", "p() :- q().")
valid("rule-head-const", 'p("fixed") :- q(y).')
valid("rule-head-int", "p(42) :- ready().")
valid("rule-repeated", "loop(x) :- edge(x, x).")
valid("rule-repeated-head", "same(x, x) :- value(x).")
valid("rule-duplicate-body", "p(x) :- q(x), q(x).")
valid("rule-recursive", "ancestor(x, z) :- parent(x, y), ancestor(y, z).")
valid("rule-unicode", "\u7956\u5148(\u7532, \u4e19) :- "
                       "\u89aa(\u7532, \u4e59), \u7956\u5148(\u4e59, \u4e19).")
valid("rule-greek", "\u03c0(x) :- \u03c1(x).")

# ---- arity identity -----------------------------------------------------------
valid("arity-three", "state().\nstate(x) :- source(x).\n"
                     "state(x, y) :- edge(x, y).\n")
valid("arity-mixed-body", "r(x) :- p(), p(x), p(x, x).\n")

# ---- duplicate facts ----------------------------------------------------------
valid("dup-facts", 'person("alice").\nperson("alice").\n')

# ---- integers -----------------------------------------------------------------
valid("big-pos", "n(99999999999999999999999999999999).")
valid("big-neg", "n(-99999999999999999999999999999999).")

# ---- invalid: UTF-8 -----------------------------------------------------------
invalid("utf8-isolated", b"p(\"a\"\x80).", "EUTF8")
invalid("utf8-overlong2", b"p(\"a\"\xc0\x80).", "EUTF8")
invalid("utf8-overlong3", b"p(\"a\"\xe0\x80\x80).", "EUTF8")
invalid("utf8-overlong4", b"p(\"a\"\xf0\x80\x80\x80).", "EUTF8")
invalid("utf8-surrogate", b"p(\"a\"\xed\xa0\x80).", "EUTF8")
invalid("utf8-too-big", b"p(\"a\"\xf4\x90\x80\x80).", "EUTF8")
invalid("utf8-five-byte", b"p(\"a\"\xf8\x88\x80\x80\x80).", "EUTF8")
invalid("utf8-truncated", b"p(\"a\"\xe2\x82).", "EUTF8")
invalid("utf8-at-start", b"\x80p().", "EUTF8")

# ---- invalid: identifiers -----------------------------------------------------
invalid("ident-non-nfc", "cafe\u0301(\"x\").", "ENFC")
invalid("ident-non-nfc-upper", "A\u030a(\"x\").", "ENFC")
invalid("ident-leading-digit", "1abc(). ", "EINTEGER")
invalid("ident-non-xid", "p\u00a0().", "ETOKEN")

# ---- invalid: integers --------------------------------------------------------
for value in ["-0", "+0", "+1", "00", "01", "-01", "001", "1_000", "0x10",
              "0X10", "0b10", "0o10", "1.", "1.0", "1e3", "1E3", "1e+3",
              "42x", "12\u03c0"]:
    invalid("int-bad-%s" % value.replace("-", "n"), "n(%s)." % value,
            "EINTEGER")
invalid("int-arabic", "n(\u0661\u0662).", "ETOKEN")
invalid("int-fullwidth", "n(\uff11\uff12).", "ETOKEN")

# ---- invalid: strings ---------------------------------------------------------
invalid("str-unterminated", 'p("abc', "ESTRING")
invalid("str-trailing-backslash", 'p("a\\', "ESTRING")
invalid("str-unknown-escape", 'p("a\\x").', "ESTRING")
invalid("str-u-empty", 'p("\\u{}").', "ESTRING")
invalid("str-u-seven", 'p("\\u{0000000}").', "ESTRING")
invalid("str-u-too-big", 'p("\\u{110000}").', "ESTRING")
invalid("str-u-surrogate", 'p("\\u{d800}").', "ESTRING")
invalid("str-u-negative", 'p("\\u{-1}").', "ESTRING")
invalid("str-u-xyz", 'p("\\u{xyz}").', "ESTRING")
invalid("str-raw-lf", b'p("a\nb").', "ESTRING")
invalid("str-raw-cr", b'p("a\rb").', "ESTRING")
invalid("str-raw-tab", b'p("a\tb").', "ESTRING")
invalid("str-raw-control", b'p("a\x01b").', "ESTRING")

# ---- invalid: syntax ----------------------------------------------------------
for i, text in enumerate([
    "p", "p(", "p()", "p(x", "p(x) :-", "p(x) :- .", "p(x) :- q(x)",
    "p(x) :- , q(x).", "p(x) :- q(x),.", "p(,).", "p(x,).", "p(,x).",
    "p(x y).", '"p"(x).', "42(x).", ".", ":- p().", "p(x)).", "p((x).",
    "p().)",
]):
    invalid("syntax-%02d" % i, text, "ESYNTAX")

# ---- invalid: groundness ------------------------------------------------------
for i, text in enumerate([
    "person(x).", 'pair("alice", y).', 'p(x, "x").', "\u7956\u5148(\u7532).",
    'p("x", y).', "p(x, 1, y).",
]):
    invalid("ground-%02d" % i, text, "EFACT")

# ---- invalid: safety ----------------------------------------------------------
for i, text in enumerate([
    "p(x) :- q().", "p(x) :- q(y).", "p(x, y) :- q(x).",
    "p(x, y, z) :- q(x, y).", "p(x) :- ready().",
    "p(a) :- q(\u0430).",
]):
    invalid("safety-%02d" % i, text, "EUNSAFE")

# ---- invalid: comments --------------------------------------------------------
for i, text in enumerate([
    "# comment", "// comment", "/* comment */", "% comment", "; comment",
    "-- comment", "p(). # x", "p(). // x", "p(/*x*/).", "p(x) /* c */ .",
]):
    invalid("comment-%02d" % i, text, "ETOKEN")

# ---- canonical ----------------------------------------------------------------
canon("can-fact", "ready().\n", "ready().\n")
canon("can-ws", 'p(  "x"  ).', 'p("x").\n')
canon("can-escape-hex", 'p("\\u{78}").', 'p("x").\n')
canon("can-escape-composed", 'p("caf\\u{e9}").', 'p("caf\u00e9").\n')
canon("can-int-zero", "n(0).", "n(0).\n")
canon("can-int-neg", "n(-42).", "n(-42).\n")
canon("can-int-big", "n(999999999999999999999).",
      "n(999999999999999999999).\n")
canon("can-rule", "p(x,y):-q(x),r(y).", "p(x, y) :- q(x), r(y).\n")
canon("can-rule-nullary", "p():-q().", "p() :- q().\n")
canon("can-multi", "a().b(x):-c(x).", "a().\nb(x) :- c(x).\n")
canon("can-string-quote", 'p("a\\"b").', 'p("a\\"b").\n')
canon("can-string-backslash", 'p("a\\\\b").', 'p("a\\\\b").\n')
canon("can-string-lf", 'p("a\\nb").', 'p("a\\nb").\n')
canon("can-string-tab", 'p("a\\tb").', 'p("a\\tb").\n')
canon("can-string-control", 'p("\\u{1f}").', 'p("\\u{1f}").\n')
canon("can-string-unicode", 'p("\u6771\u4eac").', 'p("\u6771\u4eac").\n')
canon("can-ident-unicode", "\u03c0(x):-\u03c1(x).",
      "\u03c0(x) :- \u03c1(x).\n")
canon("can-comments-in-string", 'p("#").q("//").', 'p("#").\nq("//").\n')


# ---- generated additions ------------------------------------------------------
for i in range(0, 30):
    valid("small-int-%02d" % i, "n(%d)." % i)

for i in range(1, 30):
    valid("small-neg-%02d" % i, "n(-%d)." % i)

for i, ch in enumerate("abcdefghijklmnopqrstuvwxyz"):
    valid("ident-letter-%02d" % i, "%s()." % ch)

for i, ch in enumerate("abcdefghijklmnopqrstuvwxyz"):
    valid("fact-string-letter-%02d" % i, 'p("%s").' % ch)

for i in range(0, 20):
    valid("fact-arity-%02d" % i, "p(" + ", ".join(["1"] * i) + ")."
          if i else "p().")

for i in range(0, 20):
    valid("rule-body-%02d" % i,
          "p(x) :- " + ", ".join(["q%d(x)" % j for j in range(i + 1)]) + ".")

for i in range(0, 20):
    invalid("bad-int-leading-%02d" % i, "n(0%d)." % i, "EINTEGER")

for i in range(0, 15):
    invalid("bad-int-trailing-%02d" % i, "n(%d_)." % i, "EINTEGER")

for i, text in enumerate([
    "p(x) :- q(x) .", "p(x):-q(x).", "p (x) :- q (x).",
    "p(x) :- q(x), r(y), s(z).", "p(x) :- q(x), q(x), q(x).",
    "p() :- q(), r().", "p(p) :- p(p).", "p(1) :- q(2).",
    "p(x) :- q(x), r(x, x).",
]):
    valid("rule-extra-%02d" % i, text)

for i, text in enumerate([
    "p(x) :- q(x),", "p(x) :- ) q(x).", "p() :- .",
    "p(x) :- q(x)) .", "p(x) :- (q(x).", "p(x) :- q(x) . .",
    "p(x) :- q(x),, r(x).", "p(x) :- q(x) r(x).",
]):
    invalid("syntax-extra-%02d" % i, text, "ESYNTAX")

invalid("syntax-extra-semicolon", "p(x) :- q(x), ;", "ETOKEN")

# ---- write --------------------------------------------------------------------
def write_all():
    for sub in ("valid", "invalid", "canonical"):
        path = os.path.join(HERE, sub)
        for name in os.listdir(path):
            os.remove(os.path.join(path, name))
    for i, (name, data) in enumerate(VALID):
        with open(os.path.join(HERE, "valid", "%04d-%s.dl" % (i, name)),
                  "wb") as f:
            f.write(data)
    for i, (name, data, status) in enumerate(INVALID):
        base = os.path.join(HERE, "invalid", "%04d-%s" % (i, name))
        with open(base + ".dl", "wb") as f:
            f.write(data)
        with open(base + ".expect", "w") as f:
            f.write(status)
    for i, (name, data, expected) in enumerate(CANONICAL):
        base = os.path.join(HERE, "canonical", "%04d-%s" % (i, name))
        with open(base + ".dl", "wb") as f:
            f.write(data)
        with open(base + ".out", "wb") as f:
            f.write(expected)
    print("corpus: %d valid, %d invalid, %d canonical"
          % (len(VALID), len(INVALID), len(CANONICAL)))


if __name__ == "__main__":
    write_all()

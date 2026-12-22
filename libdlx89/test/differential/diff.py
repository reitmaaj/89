#!/usr/bin/env python3
"""Differential test: libdlx89 against an independent reference parser.

The reference is a small, standalone Python implementation of DLX 1 used only
by tests. Both implementations must agree on accept/reject and, for accepted
programs, on the canonical spelling. The generator draws programs from a
bounded grammar; defects are injected one at a time for the reject cases.
"""

import os
import random
import subprocess
import sys
import tempfile
import unicodedata

# ---- reference implementation -------------------------------------------------


class RefError(Exception):
    def __init__(self, status):
        super().__init__(status)
        self.status = status


PREDICATES = ["p", "q", "r", "s", "ancestor", "\u03b1", "\u7956\u5148"]
VARIABLES = ["x", "y", "z", "\u03b1", "\u7532"]
STRINGS = ['""', '"a"', '"x y"', '"\\u{61}"', '"caf\\u{e9}"', '"\\n"', '"\\""']
INTEGERS = ["0", "1", "-1", "42", "-999999999999999999999"]


def is_start(ch):
    return ch.isalpha()


def is_continue(ch):
    if ch.isalpha() or ch.isdigit():
        return True
    return unicodedata.category(ch).startswith("M")


class Tok:
    def __init__(self, kind, text, value=None):
        self.kind = kind
        self.text = text
        self.value = value


def lex(s):
    toks = []
    i = 0
    n = len(s)
    while i < n:
        c = s[i]
        if c in " \t\r\n":
            i += 1
            continue
        if c == "(":
            toks.append(Tok("LPAREN", c))
            i += 1
            continue
        if c == ")":
            toks.append(Tok("RPAREN", c))
            i += 1
            continue
        if c == ",":
            toks.append(Tok("COMMA", c))
            i += 1
            continue
        if c == ".":
            toks.append(Tok("DOT", c))
            i += 1
            continue
        if c == ":":
            if i + 1 < n and s[i + 1] == "-":
                toks.append(Tok("NECK", ":-"))
                i += 2
                continue
            raise RefError("ETOKEN")
        if c == '"':
            j = i + 1
            out = []
            while True:
                if j >= n:
                    raise RefError("ESTRING")
                d = s[j]
                if d == '"':
                    j += 1
                    break
                if d == "\\":
                    if j + 1 >= n:
                        raise RefError("ESTRING")
                    e = s[j + 1]
                    if e in ['"', "\\"]:
                        out.append(e)
                        j += 2
                        continue
                    if e == "n":
                        out.append("\n")
                        j += 2
                        continue
                    if e == "r":
                        out.append("\r")
                        j += 2
                        continue
                    if e == "t":
                        out.append("\t")
                        j += 2
                        continue
                    if e == "u":
                        if j + 2 >= n or s[j + 2] != "{":
                            raise RefError("ESTRING")
                        k = j + 3
                        digits = ""
                        while k < n and s[k] != "}":
                            if s[k] not in "0123456789abcdefABCDEF":
                                raise RefError("ESTRING")
                            digits += s[k]
                            k += 1
                        if k >= n or not digits or len(digits) > 6:
                            raise RefError("ESTRING")
                        cp = int(digits, 16)
                        if cp > 0x10FFFF or 0xD800 <= cp <= 0xDFFF:
                            raise RefError("ESTRING")
                        out.append(chr(cp))
                        j = k + 1
                        continue
                    raise RefError("ESTRING")
                if ord(d) < 0x20 or ord(d) == 0x7F or 0x80 <= ord(d) <= 0x9F:
                    raise RefError("ESTRING")
                out.append(d)
                j += 1
            toks.append(Tok("STRING", s[i:j], "".join(out)))
            i = j
            continue
        if c == "-":
            if i + 1 < n and s[i + 1] in "0123456789":
                j = i + 1
                digits = ""
                while j < n and s[j].isdigit():
                    digits += s[j]
                    j += 1
                if digits[0] == "0" or j < n and (is_continue(s[j]) or s[j] == "."):
                    raise RefError("EINTEGER")
                toks.append(Tok("INTEGER", s[i:j], (digits, True)))
                i = j
                continue
            raise RefError("ETOKEN")
        if c.isdigit():
            j = i
            digits = ""
            while j < n and s[j].isdigit():
                digits += s[j]
                j += 1
            if digits[0] == "0" and len(digits) > 1:
                raise RefError("EINTEGER")
            if j < n and (is_continue(s[j]) or s[j] == "."):
                raise RefError("EINTEGER")
            toks.append(Tok("INTEGER", s[i:j], (digits, False)))
            i = j
            continue
        if c == "+":
            if i + 1 < n and s[i + 1].isdigit():
                raise RefError("EINTEGER")
            raise RefError("ETOKEN")
        if is_start(c):
            j = i
            ident = ""
            while j < n and is_continue(s[j]):
                ident += s[j]
                j += 1
            if unicodedata.normalize("NFC", ident) != ident:
                raise RefError("ENFC")
            toks.append(Tok("IDENT", ident))
            i = j
            continue
        raise RefError("ETOKEN")
    toks.append(Tok("EOF", ""))
    return toks


class Term:
    def __init__(self, kind, text, value=None):
        self.kind = kind
        self.text = text
        self.value = value


class Atom:
    def __init__(self, pred, terms):
        self.pred = pred
        self.terms = terms


class Clause:
    def __init__(self, head, body):
        self.head = head
        self.body = body


class Parser:
    def __init__(self, toks):
        self.toks = toks
        self.pos = 0

    def peek(self):
        return self.toks[self.pos]

    def take(self):
        t = self.toks[self.pos]
        self.pos += 1
        return t

    def parse_term(self):
        t = self.peek()
        if t.kind == "IDENT":
            self.take()
            return Term("var", t.text)
        if t.kind == "STRING":
            self.take()
            return Term("str", t.value, None)
        if t.kind == "INTEGER":
            self.take()
            return Term("int", t.text, t.value)
        raise RefError("ESYNTAX")

    def parse_atom(self):
        t = self.peek()
        if t.kind != "IDENT":
            raise RefError("ESYNTAX")
        self.take()
        if self.peek().kind != "LPAREN":
            raise RefError("ESYNTAX")
        self.take()
        terms = []
        if self.peek().kind != "RPAREN":
            terms.append(self.parse_term())
            while self.peek().kind == "COMMA":
                self.take()
                terms.append(self.parse_term())
        if self.peek().kind != "RPAREN":
            raise RefError("ESYNTAX")
        self.take()
        return Atom(t.text, terms)

    def parse(self):
        clauses = []
        while self.peek().kind != "EOF":
            head = self.parse_atom()
            if self.peek().kind == "DOT":
                self.take()
                clauses.append(Clause(head, None))
                continue
            if self.peek().kind != "NECK":
                raise RefError("ESYNTAX")
            self.take()
            body = [self.parse_atom()]
            while self.peek().kind == "COMMA":
                self.take()
                body.append(self.parse_atom())
            if self.peek().kind != "DOT":
                raise RefError("ESYNTAX")
            self.take()
            clauses.append(Clause(head, body))
        return clauses


def validate(clauses):
    for c in clauses:
        if c.body is None:
            for t in c.head.terms:
                if t.kind == "var":
                    raise RefError("EFACT")
        else:
            body_vars = set()
            for a in c.body:
                for t in a.terms:
                    if t.kind == "var":
                        body_vars.add(t.text)
            for t in c.head.terms:
                if t.kind == "var" and t.text not in body_vars:
                    raise RefError("EUNSAFE")


def escape_string(text):
    out = ['"']
    for ch in text:
        cp = ord(ch)
        if ch == '"':
            out.append('\\"')
        elif ch == "\\":
            out.append("\\\\")
        elif ch == "\n":
            out.append("\\n")
        elif ch == "\r":
            out.append("\\r")
        elif ch == "\t":
            out.append("\\t")
        elif cp < 0x20 or cp == 0x7F or 0x80 <= cp <= 0x9F:
            out.append("\\u{%x}" % cp)
        else:
            out.append(ch)
    out.append('"')
    return "".join(out)


def term_text(t):
    if t.kind == "var":
        return t.text
    if t.kind == "str":
        return escape_string(t.text)
    digits, neg = t.value
    return ("-" if neg else "") + digits


def atom_text(a):
    return a.pred + "(" + ", ".join(term_text(t) for t in a.terms) + ")"


def canonical(clauses):
    parts = []
    for c in clauses:
        text = atom_text(c.head)
        if c.body is not None:
            text += " :- " + ", ".join(atom_text(a) for a in c.body)
        parts.append(text + ".\n")
    return "".join(parts)


def reference(text):
    try:
        clauses = Parser(lex(text)).parse()
        validate(clauses)
    except RefError as exc:
        return (False, exc.status, None)
    return (True, "OK", canonical(clauses))


# ---- generator -----------------------------------------------------------------


def gen_terms(rng, variables, arity):
    terms = []
    for _ in range(arity):
        r = rng.randrange(4)
        if r == 0 and variables:
            terms.append(rng.choice(variables))
        elif r == 1:
            terms.append(rng.choice(STRINGS))
        else:
            terms.append(rng.choice(INTEGERS))
    return terms


def gen_valid(rng):
    clauses = []
    for _ in range(rng.randrange(0, 4)):
        pred = rng.choice(PREDICATES)
        arity = rng.randrange(0, 4)
        if rng.randrange(2) == 0:
            ground = []
            for _ in range(arity):
                if rng.randrange(2) == 0:
                    ground.append(rng.choice(STRINGS))
                else:
                    ground.append(rng.choice(INTEGERS))
            clauses.append(pred + "(" + ", ".join(ground) + ").")
            continue
        body = []
        body_vars = []
        for _ in range(rng.randrange(1, 4)):
            bpred = rng.choice(PREDICATES)
            barity = rng.randrange(0, 4)
            bterms = gen_terms(rng, VARIABLES, barity)
            for t in bterms:
                if t in VARIABLES:
                    body_vars.append(t)
            body.append(bpred + "(" + ", ".join(bterms) + ")")
        head_terms = []
        for _ in range(arity):
            if body_vars and rng.randrange(2) == 0:
                head_terms.append(rng.choice(body_vars))
            elif rng.randrange(2) == 0:
                head_terms.append(rng.choice(STRINGS))
            else:
                head_terms.append(rng.choice(INTEGERS))
        clauses.append(pred + "(" + ", ".join(head_terms) + ") :- " +
                       ", ".join(body) + ".")
    return "".join(clauses)


def gen_invalid(rng):
    kind = rng.randrange(6)
    if kind == 0:
        return "person(x)."
    if kind == 1:
        return "p(x) :- q(y)."
    if kind == 2:
        return "n(-0)."
    if kind == 3:
        return "n(01)."
    if kind == 4:
        return "p(x) :- q(x)"  # missing period
    if kind == 5:
        return "cafe\u0301(\"x\")."  # non-NFC identifier
    return "# comment"


def run_check(binary, path, mode):
    res = subprocess.run([binary, mode, path], capture_output=True, check=True)
    return res.stdout.decode("utf-8")


def main():
    if len(sys.argv) < 2:
        print("usage: diff.py CHECK_BINARY [N]", file=sys.stderr)
        return 2
    binary = sys.argv[1]
    n = int(sys.argv[2]) if len(sys.argv) > 2 else int(
        os.environ.get("DLX89_DIFF_N", "500"))
    rng = random.Random(20241003)
    failures = 0
    with tempfile.TemporaryDirectory() as tmp:
        path = os.path.join(tmp, "case.dlx")
        for i in range(n):
            if i % 2 == 0:
                text = gen_valid(rng)
            else:
                text = gen_invalid(rng)
            with open(path, "wb") as f:
                f.write(text.encode("utf-8"))
            want_ok, want_status, want_canon = reference(text)
            got = run_check(binary, path, "parse").strip()
            got_ok = got == "OK"
            if got_ok != want_ok:
                failures += 1
                print("MISMATCH accept: %r C=%s ref=%s" %
                      (text, got, want_status), file=sys.stderr)
                continue
            if not got_ok:
                if got != want_status:
                    failures += 1
                    print("MISMATCH status: %r C=%s ref=%s" %
                          (text, got, want_status), file=sys.stderr)
                continue
            got_canon = run_check(binary, path, "write")
            if got_canon != want_canon:
                failures += 1
                print("MISMATCH canon: %r C=%r ref=%r" %
                      (text, got_canon, want_canon), file=sys.stderr)
    if failures != 0:
        print("differential: %d failure(s)" % failures, file=sys.stderr)
        return 1
    print("differential: ok (%d cases)" % n)
    return 0


if __name__ == "__main__":
    sys.exit(main())

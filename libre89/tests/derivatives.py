"""Independent Brzozowski derivative oracle; no NFA or DFA construction."""
from functools import lru_cache
import random
import subprocess
import sys

ZERO = ("zero",)
ONE = ("one",)
A = ("symbol", "a")
B = ("symbol", "b")


def alt(a, b):
    if a == ZERO:
        return b
    if b == ZERO or a == b:
        return a
    return ("alt", a, b)


def cat(a, b):
    if ZERO in (a, b):
        return ZERO
    if a == ONE:
        return b
    if b == ONE:
        return a
    return ("cat", a, b)


def star(a):
    if a in (ZERO, ONE):
        return ONE
    if a[0] == "star":
        return a
    return ("star", a)


@lru_cache(maxsize=100000)
def nullable(r):
    k = r[0]
    if k in ("zero", "symbol"):
        return False
    if k in ("one", "star"):
        return True
    if k == "alt":
        return nullable(r[1]) or nullable(r[2])
    if k == "cat":
        return nullable(r[1]) and nullable(r[2])
    raise AssertionError(r)


@lru_cache(maxsize=100000)
def derivative(r, c):
    k = r[0]
    if k in ("zero", "one"):
        return ZERO
    if k == "symbol":
        return ONE if r[1] == c else ZERO
    if k == "alt":
        return alt(derivative(r[1], c), derivative(r[2], c))
    if k == "cat":
        a, b = r[1:]
        head = cat(derivative(a, c), b)
        return alt(head, derivative(b, c)) if nullable(a) else head
    if k == "star":
        return cat(derivative(r[1], c), r)
    raise AssertionError(r)


def spelling(r):
    k = r[0]
    if k == "zero":
        return "[]"
    if k == "one":
        return "()"
    if k == "symbol":
        return r[1]
    if k == "star":
        return "(" + spelling(r[1]) + ")*"
    if k in ("alt", "cat"):
        return "(" + spelling(r[1]) + ("|" if k == "alt" else "") + spelling(r[2]) + ")"
    raise AssertionError(r)


def expressions():
    # Raw constructors deliberately preserve reducible syntax.
    base = [ZERO, ONE, A, B]
    level1 = base + [("star", a) for a in base]
    level1 += [(k, a, b) for k in ("alt", "cat") for a in base for b in base]
    yield from level1
    yield from (("star", a) for a in level1)
    yield from ((k, a, b) for k in ("alt", "cat") for a in level1 for b in level1)
    rng = random.Random(89)
    def sample(depth):
        if depth == 0 or rng.randrange(4) == 0:
            return rng.choice(base)
        k = rng.choice(("alt", "cat", "star"))
        a = sample(depth - 1)
        return (k, a) if k == "star" else (k, a, sample(depth - 1))
    for _ in range(250):
        yield sample(5)


def expected(r):
    out = []
    for n in range(6):
        for mask in range(1 << n):
            q = r
            best = 1 if nullable(q) else 0
            for i in range(n):
                q = derivative(q, "b" if mask & (1 << i) else "a")
                if nullable(q):
                    best = i + 2
            out.append(str(int(nullable(q))) + str(best))
    return "".join(out)


def repeated(r, count):
    result = ONE
    for _ in range(count):
        result = cat(result, r)
    return result


def interval(r, lower, upper):
    # Independent union of exact powers, rather than optional factors.
    if upper is None:
        return cat(repeated(r, lower), star(r))
    result = ZERO
    for count in range(lower, upper + 1):
        result = alt(result, repeated(r, count))
    return result


def main():
    cases = {spelling(r): r for r in expressions()}
    # Independently test syntactic sugar against its algebraic expansion.
    cases.update({"a+": cat(A, star(A)), "a?": alt(ONE, A),
                  "(a+)+": cat(A, star(A)), "(a?)*": star(A),
                  "[ab]": alt(A, B), "[a-b]*": star(alt(A, B)),
                  "a|": alt(A, ONE), "|b": alt(ONE, B)})
    for r in (ZERO, ONE, A, B, alt(A, B), cat(A, B),
              alt(ONE, A), star(B), cat(A, star(B))):
        atom = "(" + spelling(r) + ")"
        for lower in range(6):
            cases[atom + "{%d}" % lower] = interval(r, lower, lower)
            cases[atom + "{%d,}" % lower] = interval(r, lower, None)
            cases[atom + "{,%d}" % lower] = interval(r, 0, lower)
            for upper in range(lower, 6):
                cases[atom + "{%d,%d}" % (lower, upper)] = interval(r, lower, upper)
    cases.update({"(a{2,3}){2}": repeated(interval(A, 2, 3), 2),
                  "(a{,2}b){1,2}": interval(cat(interval(A, 0, 2), B), 1, 2),
                  "a{2}b|b{3}": alt(cat(repeated(A, 2), B), repeated(B, 3)),
                  "(a{2,3})*": star(interval(A, 2, 3)),
                  "a{0002,0003}": interval(A, 2, 3)})
    result = subprocess.run([sys.argv[1]], input="\n".join(cases) + "\n",
                            text=True, capture_output=True, check=True)
    lines = result.stdout.splitlines()
    assert len(lines) == len(cases), (len(lines), len(cases), result.stderr)
    for (pattern, r), got in zip(cases.items(), lines):
        want = expected(r)
        assert got == want, (pattern, got, want)
    print(f"derivatives: {len(cases)} expressions, {len(cases) * 63} words, four engines")


if __name__ == "__main__":
    main()

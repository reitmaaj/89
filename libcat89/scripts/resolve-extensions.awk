# Resolve an extension manifest in dependency order.
# -v profile=standard|full|selected -v requested="name ..."
# Validate the complete manifest before emitting any selected names.

function fail(message) {
    print "extension manifest: " message > "/dev/stderr"
    failed = 1
    exit 1
}

function visit(name,   deps, n, i) {
    if (!(name in kind))
        fail("unknown extension " name)
    if (state[name] == 1)
        fail("dependency cycle involving " name)
    if (state[name] == 2)
        return
    state[name] = 1
    n = split(dependencies[name], deps, " ")
    for (i = 1; i <= n; ++i)
        if (deps[i] != "")
            visit(deps[i])
    state[name] = 2
    if (emit)
        print name
}

BEGIN {
    emit = 0
    count = 0
}

/^[[:space:]]*#/ || NF == 0 { next }

{
    if ($1 !~ /^[a-z][a-z0-9_]*$/)
        fail("invalid name " $1)
    if ($1 in kind)
        fail("duplicate name " $1)
    if ($2 != "standard" && $2 != "optional")
        fail("invalid profile for " $1)
    kind[$1] = $2
    order[++count] = $1
    dependencies[$1] = ""
    for (i = 3; i <= NF; ++i) {
        if ($i !~ /^[a-z][a-z0-9_]*$/)
            fail("invalid dependency " $i)
        dependencies[$1] = dependencies[$1] " " $i
    }
}

END {
    if (failed)
        exit 1
    for (i = 1; i <= count; ++i)
        visit(order[i])
    for (name in state)
        delete state[name]
    emit = 1

    if (profile == "standard" || profile == "full") {
        for (i = 1; i <= count; ++i)
            if (profile == "full" || kind[order[i]] == "standard")
                visit(order[i])
    } else if (profile == "selected") {
        n = split(requested, selected, " ")
        if (n == 0 || requested ~ /^[[:space:]]*$/)
            fail("selected profile needs at least one extension")
        for (i = 1; i <= n; ++i)
            if (selected[i] != "")
                visit(selected[i])
    } else {
        fail("unknown profile " profile)
    }
}

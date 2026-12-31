{
    sub(/[ \t\r]+$/, "") # trailing whitespace
    sub(/^[ \t]+/, "")   # existing indent
}

/^$/ { print; next }

/^\.(align|p2align|balign|type|size|set)([ \t]|$)/ { print indent $0; next }

/^[ \t]*#/ ||
/^[A-Za-z0-9_.$]+:/ ||
/^\.(section|text|data|bss|globa?l|code(16|32|64)|type|macro|pushsection|popsection|endm|rept|endr)([ \t]|$)/ {
    indent = ""
    print
    next
}

# everything else gets 4 spaces of indent
{
    indent = "    "
    print indent $0
}
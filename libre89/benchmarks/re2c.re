/* Benchmark inputs are ASCII NUL-terminated strings. */
int bench_re2c(const unsigned char *input)
{
    const unsigned char *YYCURSOR, *YYMARKER;
    YYCURSOR = YYMARKER = input;
    (void)YYMARKER;
    /*!re2c
    re2c:define:YYCTYPE = "unsigned char";
    re2c:yyfill:enable = 0;
    [a-z]+[0-9]+ "\x00" { return 1; }
    * { return 0; }
    "\x00" { return 0; }
    */
}

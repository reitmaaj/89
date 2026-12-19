# Extension boundary scenarios

- Given two backend instances with the same private token, each lookup returns
  only that instance's context.
- Given a different token or anonymous category, lookup fails with DOMAIN
  and clears the output without accessing the foreign context.
- Given a matching token and NULL context, lookup succeeds with NULL.
- Invalid construction leaves context ownership with the caller; a successful
  category destroys its context exactly once at final release.
- The standalone core archive links the extension tests with no concrete
  backend. The standard test suite retains fixed-point coverage.

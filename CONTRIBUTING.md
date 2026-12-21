# Contributing

We do accept contributions of bug reports, suggestions or pull requests. However, we
expect the potential contributor to do some work on par with what we would do when
reviewing the contribution:

- For bug reports, please provide a compilable C snippet.
- For suggestions, please make sure to provide as much context as possible for your need. We won't implement quick-wins or any feature that we don't think is valuable for users.
- For code contributions, add tests, make sure to follow existing conventions, and document the changes on the API surface.

All issues and contributions will be reviewed on Codeberg:

https://codeberg.org/kmruiz/ccli.h

You are free to also open issues in GitHub, but PRs will be ignored and closed. Only PRs in Codeberg will be reviewed to avoid AI slop PRs.

## LLM Contributions

We _do not accept_ code written by LLMs without human interaction or supervision. There are several reasons for this, but mainly:

- We can't force a license to LLM code, as we don't know from where it was generated.
- LLMs allow writing code fast, but C is a language that requires writing code slow and review thoroughly.

We do accept, however, bug reports that were researched using LLMs. If you use LLMs to
reproduce a specific bug and you want to contribute an issue, feel free to do so.

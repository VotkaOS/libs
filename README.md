# VotkaOS libs

Official library (plugin) list of **VotkaOS**.
VotkaOS reads the table below when you type `vk list` or `vk install NAME`, so this file is the source of truth:
a library that is not in the table can only be installed with `-l LINK` (unverified).

> In VotkaOS:
> ```
> vk list                     # what exists, versions, what you have
> vk install ascii           # download an approved library
> vk update                   # update everything you installed
> vk install ascii -l https://example.com/ascii.vkl     # any link, NOT approved (asks YES)
> ```
> Downloads use VotkaOS's own network. VotkaOS has no TLS yet and GitHub only serves https, so set an http mirror once:
> `vk mirror http://HOST/PATH/`  (see `src/tools/vkmirror.py` and `vkmirror.php` in the VotkaOS repo).

## Library list

Do not change the header lines. Each row is one library. **Keep the text in plain English/ASCII**,
the VotkaOS screen cannot show other alphabets.

| name | version | status | os | source | description |
|------|---------|--------|----|--------|-------------|
| ascii | 1.0.0 | stable | 0.4.1 | libs | ascii TEXT: prints TEXT as big ASCII letters |

### Columns

| column | meaning |
|--------|---------|
| `name` | library name = the command to type. `a-z 0-9 - _`, max 15 characters |
| `version` | latest version, `major.minor.patch`. VotkaOS compares it with the installed one: different = `vk update` installs it |
| `status` | `stable` installs normally. `beta` installs with a warning. `deprecated` installs with a warning, use something else. `soon` is announced but cannot be installed yet |
| `os` | oldest VotkaOS that can run it. If the user's VotkaOS is older, `vk install` refuses |
| `source` | `libs` = file is `NAME/NAME.vkl` in this repository. Or a direct link to a `.vkl` file (for libraries that live in another repository, for example `https://github.com/VotkaOS/snake-plus/blob/main/snake-plus.vkl`) |
| `description` | one short line, plain ASCII |

Limits (VotkaOS reads the list into a fixed buffer): README.md at most 16 KB, at most 48 rows, a `.vkl` file at most 4096 bytes.

## Add or update a library

1. Build it with [SDK-Libs](https://github.com/VotkaOS/SDK-Libs): `./vkl-build.sh mylib.c`
2. Put `mylib/mylib.vkl` (and the source `mylib/mylib.c`) in this repository.
3. Add or edit its row in the table. The `version` and `os` in the row **must be the same** as inside the `.vkl` file.
4. Run `python3 tools/check_index.py`. It also runs on every push (GitHub Actions). Fix what it reports.
5. Commit to `main`. VotkaOS reads `main` directly, so it is live right away.

Third-party authors: open a Pull Request with steps 1-4. A maintainer reads the source before merging, that review is what
"approved" means. Plugins run with full control of the machine, so the source must be in the PR.

## Test before pushing

```
python3 /path/to/Open-Source/src/tools/vkmirror.py --local .      # serves this folder on port 8080
# in VotkaOS (QEMU / VirtualBox NAT):  vk mirror http://10.0.2.2:8080/
```

#!/usr/bin/env python3
"""Checks the library table in README.md against the .vkl files in this repository.

usage: python3 tools/check_index.py        (exit code 0 = everything is fine)
"""
import os
import re
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MAGIC, API, MAXSIZE = 0x314C4B56, 1, 4096
HDR = struct.Struct("<II16sIII48s12s")              # 96-byte .vkl header
STATUS = {"stable", "beta", "deprecated", "soon"}
HEADER_ROW = "| name | version | status | os | source | description |"
errors, warnings = [], []


def err(msg):
    errors.append(msg)


def ver(v):
    return "%d.%d.%d" % (v >> 16, (v >> 8) & 255, v & 255)


def main():
    raw = open(os.path.join(ROOT, "README.md"), "rb").read()
    if len(raw) > 16 * 1024:
        err("README.md is %d bytes, VotkaOS reads at most 16 KB" % len(raw))
    rows, in_table = [], False
    for line in raw.decode("utf-8").splitlines():
        if line.strip() == HEADER_ROW:
            in_table = True
            continue
        if not in_table:
            continue
        if not line.startswith("|"):
            break
        if re.fullmatch(r"\|[-| ]+\|", line.strip()):
            continue
        rows.append([c.strip() for c in line.strip().strip("|").split("|")])
    if not in_table:
        err("the library table (header row) was not found in README.md")
    if len(rows) > 48:
        err("%d rows, VotkaOS reads at most 48" % len(rows))

    seen = set()
    for cells in rows:
        if len(cells) != 6:
            err("row %r does not have 6 columns" % "|".join(cells))
            continue
        name, version, status, osv, source, desc = cells
        where = "[%s]" % name
        if not re.fullmatch(r"[a-z0-9_-]{1,15}", name):
            err("%s bad name (a-z 0-9 - _, max 15 characters)" % where)
        if name in seen:
            err("%s listed twice" % where)
        seen.add(name)
        for label, value in (("version", version), ("os", osv)):
            if not re.fullmatch(r"\d+\.\d+\.\d+", value):
                err("%s %s %r must look like 1.2.3" % (where, label, value))
        if status not in STATUS:
            err("%s status %r must be one of %s" % (where, status, ", ".join(sorted(STATUS))))
        if not desc or not all(32 <= ord(c) < 127 for c in desc):
            err("%s description must be one line of plain ASCII" % where)
        if source != "libs":
            if not re.match(r"https?://", source):
                err("%s source must be 'libs' or an http(s) link" % where)
            continue
        vkl = os.path.join(ROOT, name, name + ".vkl")
        if not os.path.isfile(vkl):
            err("%s file %s/%s.vkl is missing" % (where, name, name))
            continue
        if not os.path.isfile(os.path.join(ROOT, name, name + ".c")):
            err("%s source %s/%s.c is missing (it is required for review)" % (where, name, name))
        data = open(vkl, "rb").read()
        if len(data) > MAXSIZE:
            err("%s %d bytes, a .vkl can be at most %d" % (where, len(data), MAXSIZE))
        if len(data) < HDR.size:
            err("%s file is smaller than the 96-byte header" % where)
            continue
        magic, api, hname, hver, hos, _entry, _desc, _ = HDR.unpack_from(data)
        hname = hname.split(b"\0")[0].decode("ascii", "replace")
        if magic != MAGIC:
            err("%s is not a .vkl file (bad magic)" % where)
        elif api != API:
            err("%s built for API %d, this list supports API %d" % (where, api, API))
        if hname != name:
            err("%s name inside the file is %r" % (where, hname))
        if ver(hver) != version:
            err("%s version in README is %s but inside the file it is %s" % (where, version, ver(hver)))
        if ver(hos) != osv:
            err("%s os in README is %s but inside the file it is %s" % (where, osv, ver(hos)))

    for entry in sorted(os.listdir(ROOT)):
        if os.path.isfile(os.path.join(ROOT, entry, entry + ".vkl")) and entry not in seen:
            warnings.append("%s/%s.vkl exists but is not in the README table" % (entry, entry))

    for w in warnings:
        print("warning:", w)
    for e in errors:
        print("ERROR:", e)
    if errors:
        print("%d error(s)" % len(errors))
        return 1
    print("OK: %d librar%s checked" % (len(rows), "y" if len(rows) == 1 else "ies"))
    return 0


if __name__ == "__main__":
    sys.exit(main())

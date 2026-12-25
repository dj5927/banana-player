#!/usr/bin/env python3
"""Apply exact reviewed UI translations. IDs/filenames/media data/protocols are not translated."""
import collections, re, json, pathlib
root=pathlib.Path(__file__).resolve().parent.parent
catalog=dict(line.rstrip('\n').replace(r'\s',' ').split('\t',1) for line in (root/'tools/kr-ui.tsv').read_text().splitlines() if '\t' in line)
# Lexical scan, skip comments and character literals. Translate string literals in UI
# sources only, plus visible setting labels. Exact strings avoid translating user files.
token=re.compile(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'',re.S)
def decode(s):
    raw=s[1:-1]
    # C++ hex escaped UTF-8 must decode as bytes (not Latin-1).
    try:
        parts=re.split(r'(\\x[0-9a-fA-F]{2})',raw)
        b=b''.join(bytes([int(t[2:],16)]) if t.startswith('\\x') and len(t)==4 else t.encode() for t in parts)
        return re.sub(r'\\u([0-9a-fA-F]{4})',lambda m:chr(int(m[1],16)),b.decode())
    except (ValueError,UnicodeError):return raw
counts=collections.Counter()
for path in sorted((root/'src').glob('ui*')):
    if path.suffix not in ('.h','.cpp'): continue
    s=path.read_text()
    def repl(m):
        q=m[0]
        if not q.startswith('"'): return q
        value=decode(q)
        # Exact UI text, never raw API values. Preserve format specifiers.
        if value not in catalog: return q
        if value == "Accept" and re.search(r"(?:emplace_back\(|\.first == )$", s[max(0,m.start()-40):m.start()]): return q
        counts[path.name]+=1
        return json.dumps(catalog[value],ensure_ascii=False)
    out=token.sub(repl,s)
    if out!=s:path.write_text(out)
# Settings choice IDs and serialized values are fixed; localize labels and descriptions only.
path=root/'src/settings.cpp';s=path.read_text()
def translate_line(line):
    return token.sub(lambda m:json.dumps(catalog[decode(m[0])],ensure_ascii=False) if m[0].startswith('"') and decode(m[0]) in catalog else m[0],line)
lines=s.splitlines(keepends=True);active=False
for i,line in enumerate(lines):
    if re.search(r'\b(static const char\*|const char\*)\s+\w+(LABELS|NAMES|SHOWN_[A-Z_]+)',line) or re.search(r'\bSHOWN_\w+\[',line):
        active=True
    if active or '.page(' in line or 'return d.shown ? d.shown[on]' in line:
        lines[i]=translate_line(line)
    if active and '};' in line:active=False
path.write_text(''.join(lines))
# Update corresponding assertions only, never expected serialized keys.
p=root/'tests/core_test.cpp';s=p.read_text()
s=re.sub(r'(CHECK_EQ\(settingValueText\([^\n]+?\), )("[^"]*")',lambda m:m[1]+(json.dumps(catalog[decode(m[2])],ensure_ascii=False) if decode(m[2]) in catalog else m[2]),s)
p.write_text(s)
print("localized exact UI literals:",sum(counts.values()),"files:",len(counts),"catalog:",len(catalog))

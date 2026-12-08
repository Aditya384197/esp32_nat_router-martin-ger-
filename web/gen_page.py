#!/usr/bin/env python3
"""Turns web/page.html into main/web_page.h (C string). Run from the project root: python3 web/gen_page.py"""
import os
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, 'page.html'), encoding='utf-8').read()
lines = [l.strip() for l in src.splitlines() if l.strip()]
out = ['/* GENERATED from web/page.html by web/gen_page.py - edit the HTML, then re-run the script. */',
       'static const char PAGE[] =']
for l in lines:
    out.append('"' + l.replace('\\', '\\\\').replace('"', '\\"') + '\\n"')
out[-1] += ';'
open(os.path.join(here, '..', 'main', 'web_page.h'), 'w', encoding='utf-8').write('\n'.join(out) + '\n')
print('web_page.h written,', sum(len(l) + 1 for l in lines), 'bytes of HTML')

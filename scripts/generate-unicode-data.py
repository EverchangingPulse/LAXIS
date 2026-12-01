import regex, pathlib
import importlib.metadata
assert importlib.metadata.version("regex") == "2026.5.9", "Use regex 2026.5.9 (Unicode 17.0.0)"
root=pathlib.Path(__file__).resolve().parents[1]; allchars=''.join(chr(i) for i in range(0x110000))
props=['CR','LF','Control','Extend','ZWJ','Regional_Indicator','Prepend','SpacingMark','L','V','T','LV','LVT']
# generate disjoint ranges directly from Unicode 17 property data in regex 2026.5.9
entries=[]
for i,p in enumerate(props,1):
 for m in regex.finditer(r'\p{Grapheme_Cluster_Break='+p+r'}+',allchars): entries.append((m.start(),m.end()-1,i))
inc=[]
for i,p in enumerate(['Consonant','Extend','Linker'],1):
 for m in regex.finditer(r'\p{Indic_Conjunct_Break='+p+r'}+',allchars):inc.append((m.start(),m.end()-1,i))
ep=[(m.start(),m.end()-1,1) for m in regex.finditer(r'\p{Extended_Pictographic}+',allchars)]
with (root/'src/unicode_data.hpp').open('w') as f:
 f.write('#pragma once\n#include <cstdint>\nnamespace lisp::unicode {\nstruct Range { uint32_t first,last; unsigned property; };\n')
 for name,data in [('grapheme_properties',entries),('indic_properties',inc),('pictographic_properties',ep)]:
  f.write('inline constexpr Range '+name+'[] = {\n')
  for a,b,p in sorted(data): f.write(f'    {{0x{a:X},0x{b:X},{p}}},\n')
  f.write('};\n')
 f.write('}\n')
print(len(entries),len(inc),len(ep))

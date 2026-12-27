import pathlib,sys,re
P=pathlib.Path
sdk=P('' + __import__('os').environ['KENNEL'] + '')
sys.path.insert(0,str(sdk/'tools/kennel'))
import reloc
exports=set(re.findall(r'"(_[a-zA-Z0-9_]+)"',(sdk/'synth_sdk/kennel/kn_exports.c').read_text()))
for f in sorted(P("dist").glob('*.knl')):
 p=reloc.parse(f.read_bytes())
 print(f,len(p["imports"]),[n for n in p["imports"] if any(k in n for k in ("_nfp","_bank_busy","_kn_fat","_kn_img","_kn_fxp"))])
 assert set(p['imports'])<=exports, set(p['imports'])-exports
 assert p['type_name']==f.stem and p['kind']==3
 for base in [0x1000000,0x1200000]:
  reloc.relocate(p,base,{n:0x1800000+4*i for i,n in enumerate(p['imports'])},stubs=True)
 print(f,'CRC/imports/relocation OK')

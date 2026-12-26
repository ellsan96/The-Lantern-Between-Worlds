"""blender -b -P export_some.py -- Nook Cape_Short ...   writes only the named models into Art/Export"""
import sys,os; HERE=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,HERE)
from people import *; EX=os.path.join(HERE,'..','Export'); bpy.ops.wm.read_factory_settings(use_empty=True); P,_=all_people()
for n in sys.argv[sys.argv.index('--')+1:]: export(P[n],EX,uv=3.0) if n in P else export(ALL[n](),EX); print('WROTE',n)

import pathlib
p = pathlib.Path('src/game/replay.cpp')
t = p.read_text()
old = '    if (!haveSmooth)'
new = '    static Vec smoothTarget{0,0,0}; static bool haveSmooth=false; static Vec prevTarget{0,0,0}; static bool havePrevTarget=false;\n    if (!haveSmooth)'
t = t.replace(old, new, 1)
p.write_text(t)
print('fixed replay')

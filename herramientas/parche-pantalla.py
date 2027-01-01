# Cambios en NativeLegacyDisplay (mouseos/GopFramebuffer): avisar de cada cuadro a K10Board.cpp y copiar entero mientras hay texto.
import sys
f = sys.argv[1]; s = open(f).read()
a = 'extern "C" bool native_legacy_prepare_scanout(void);\n'; assert s.count(a) == 1
s = s.replace(a, a + 'extern "C" bool k10_cuadro(const void *,uint64_t,uint32_t,uint32_t);\n')
b = '        // The two content scans read every pixel again;'; assert s.count(b) == 1
s = s.replace(b, '        if(k10_cuadro(reinterpret_cast<const void *>(source->getVirtualAddress()),sourceStride,width,height))shadowValid=false;\n' + b)
c = 'primary=video.v_display==1;'; assert s.count(c) == 1
s = s.replace(c, 'primary=true;')   # aqui v_display=0 (modo texto) tambien es la pantalla principal
open(f, 'w').write(s)

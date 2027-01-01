# PROYECTO JOSH, paso 5d: junta el kernel, la descripcion de la tablet y los argumentos en una imagen lista para la RAM.
import struct, zlib, os, hashlib
MB = 0x2000000
Q, I = (lambda *v: struct.pack("<%dQ" % len(v), *v)), (lambda *v: struct.pack("<%dI" % len(v), *v))
def nodo(nombre, props=(), hijos=()):
    ps = [("name", nombre.encode() + b"\0"), *props]; r = I(len(ps), len(hijos))
    for k, d in ps: r += struct.pack("<32sI", k.encode(), len(d)) + d + bytes(-len(d) % 4)
    return r + b"".join(hijos)
def nvram():
    def cab(n, t):
        c = bytearray(struct.pack("<BBH12s", 0x70, 0, t // 16, n)); s = sum(c)
        while s > 255: s = (s & 255) + (s >> 8)
        c[1] = s; return c
    d = bytearray(8192); d[:16] = cab(b"nvram", 32); d[32:48] = cab(b"common", 2064); d[2096:2112] = cab(b"free", 8192 - 2096)
    struct.pack_into("<I", d, 16, zlib.adler32(d[20:]))
    return [("nvram-bank-size", I(8192)), ("nvram-bank-count", I(1)), ("nvram-current-bank", I(0)), ("nvram-proxy-data", bytes(d))]
def arbol(nucleos=1, reloj=13000000, io=(0x10000000, 0x10000000), gic=((0x10221000, 0x1000), (0x10222000, 0x2000)), mmc=None, raiz=None, confianza=False, datos=False):
    cpus = [nodo("cpu%d" % n, [("state", b"waiting\0" if n else b"running\0"), ("reg", I(n)), ("device_type", b"cpu\0"),
            ("compatible", b"arm,cortex-a53\0"), ("timebase-frequency", I(reloj))]) for n in range(nucleos)]
    return nodo("device-tree", [("model", b"iPad7,1\0"), ("target-type", b"J120\0"), ("compatible", b"dragontouch,k10\0mediatek,mt8163\0"),
                                ("#address-cells", I(2)), ("#size-cells", I(2))], [
        nodo("chosen", [("random-seed", os.urandom(64)), ("unique-chip-id", Q(0x4a4f5348)), ("chip-id", I(0x8163)), ("osenvironment", b"main\0"),
                        ("dram-base", Q(0x40000000)), ("dram-size", Q(0x80000000)), ("crypto-hash-method", b"sha2-384\0"),
                        ("amfi-only-platform-code", I(1)),
                        # disco del sistema: el volumen de iPadOS, por su identificador
                        *([("root-matching", ("<dict><key>IOProviderClass</key><string>IOMedia</string><key>IOPropertyMatch</key><dict><key>UUID</key><string>%s</string></dict></dict>" % raiz).encode() + b"\0")] if raiz else []),
                        # estado de seguridad y datos como en el port de referencia (mouseos/UniXNU-a04br3, make-a04br3-adt.py)
                        ("certificate-production-status", I(0)), ("effective-production-status-ap", I(0)),
                        ("certificate-security-mode", I(1)), ("effective-security-mode-sep", I(1)),
                        *([("ephemeral-storage", I(1))] if datos else []),
                        *nvram()], [nodo("memory-map", ([("PackedRAMDisk", bytes(16))] if datos else []) + ([("TrustCache", bytes(16))] if confianza else [])), nodo("manifest-properties")]),
        nodo("cpus", hijos=cpus),
        *([nodo("psci", [("compatible", b"arm,psci-1.0\0"), ("method", b"smc\0")])] if nucleos > 1 else []),
        nodo("defaults", [("sleep-disabled", I(1)), ("kern.maxvnodes", I(33792))]), nodo("options"),
        nodo("buttons", [("compatible", b"buttons\0"), ("device_type", b"buttons\0"), ("button-names", b"hold\0voldown\0volup\0"), ("home-button-type", I(2))]),
        # identidad del iPad7,1 original, que MobileGestalt y SpringBoard leen de aqui
        nodo("product", [("product-name", b"iPad Pro (12.9-inch) (2nd generation)\0"), ("model", b"dragontouch,k10\0"), ("product-description", b"iPad Pro (12.9-inch) (2nd generation)\0"),
                         ("artwork-device-idiom", b"pad\0"), ("artwork-device-subtype", I(2732)), ("artwork-scale-factor", I(2)), ("artwork-display-gamut", b"P3\0"),
                         ("compatible-device-fallback", b"iPad6,7\0"), ("thin-bezel", I(1))]),
        nodo("arm-io", [("device_type", b"arm-io\0"), ("#address-cells", I(2)), ("#size-cells", I(2)), ("ranges", Q(0, *io))], [
            nodo("intc", [("compatible", b"arm,gic-400\0"), ("reg", Q(gic[0][0] - io[0], gic[0][1], gic[1][0] - io[0], gic[1][1]))]),
            # controlador de la memoria interna: mismos registros que el del MT8167, por eso lleva su nombre
            *([nodo("mmc0", [("compatible", b"mediatek,mt8167-mmc\0"), ("reg", Q(mmc - io[0], 0x1000))])] if mmc else [])])])
def macho(d):
    m = struct.unpack_from("<8I", d)
    if m[:2] != (0xfeedfacf, 0x100000c) or m[3] != 2: raise ValueError("no es un kernel arm64")
    o, segs, ent = 32, [], None
    for _ in range(m[4]):
        c, l = struct.unpack_from("<2I", d, o)
        if c == 0x19:
            va, vs, fo, fs = struct.unpack_from("<4Q", d, o + 24)
            if vs: segs.append((va, vs, fo, fs))
        elif c == 5: ent = struct.unpack_from("<Q", d, o + 272)[0]
        o += l
    return segs, ent
def valida(d):
    """Lista de confianza: modulos version 2 con las huellas en orden, como la revisa DarwinBoot."""
    n = struct.unpack_from("<I", d)[0]; o = list(struct.unpack_from("<%dI" % n, d, 4)) + [len(d)]; total = 0
    for a, z in zip(o, o[1:]):
        v, k = struct.unpack_from("<I", d, a)[0], struct.unpack_from("<I", d, a + 20)[0]; h = [d[a + 24 + 24 * i:a + 44 + 24 * i] for i in range(k)]
        if v != 2 or z - a != 24 + 24 * k or h != sorted(set(h)): raise ValueError("lista de confianza danada")
        total += k
    return total
def arma(kernel, ram, tam, video, args, tree, confianza=b"", datos=b""):
    """ram: principio de la zona de XNU, alineado a 32 MB. Devuelve direccion de carga, imagen, entrada y boot_args."""
    segs, ent = macho(kernel); base = min(s[0] for s in segs); fin = max(s[0] + s[1] for s in segs)
    if ram % MB: raise ValueError("zona mal alineada")
    pa = ram + (base & (MB - 1)); al = lambda x: (x + 0x3fff) & ~0x3fff
    a = al(pa + fin - base); t = a + 0x4000; c = al(t + len(tree)); usado = c; extra = []
    for n, d in ((b"PackedRAMDisk", datos), (b"TrustCache", confianza)):
        if not d: continue
        p = tree.index(n.ljust(32, b"\0")) + 36; tree = tree[:p] + Q(usado, len(d)) + tree[p + 16:]; extra.append((usado, d)); usado = al(usado + len(d))
    im = bytearray(usado - pa)
    for va, vs, fo, fs in segs: im[va - base:va - base + fs] = kernel[fo:fo + fs]
    im[t - pa:t - pa + len(tree)] = tree
    for p, d in extra: im[p - pa:p - pa + len(d)] = d
    va = lambda p: base + p - pa
    b = struct.pack("<HHIQQQQ", 2, 2, 0, base, pa, tam, usado) + Q(*video) + I(0, 0) + Q(va(t)) + I(len(tree))
    if len(b) != 0x6c or len(args) > 1000: raise ValueError("argumentos")
    b += args.encode().ljust(1024, b"\0") + I(0) + Q(0, tam)
    im[a - pa:a - pa + len(b)] = b
    return pa, bytes(im), pa + ent - base, a

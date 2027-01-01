# Cifra un archivo con la llave publica del dueno: solo su PC, con la llave privada, puede abrirlo.
import struct, sys
from Cryptodome.Cipher import AES, PKCS1_OAEP
from Cryptodome.Hash import SHA256
from Cryptodome.PublicKey import RSA
from Cryptodome.Random import get_random_bytes
llave, entra, sale = sys.argv[1:]
k = get_random_bytes(32); d = open(entra, "rb").read(); c = AES.new(k, AES.MODE_GCM, nonce=get_random_bytes(12)); x, t = c.encrypt_and_digest(d)
w = PKCS1_OAEP.new(RSA.import_key(open(llave, "rb").read()), SHA256).encrypt(k)
open(sale, "wb").write(b"JOSHCIF1" + struct.pack("<I", len(w)) + w + c.nonce + t + x)
print("cifrado", len(d), "bytes, sha256 del original", SHA256.new(d).hexdigest())

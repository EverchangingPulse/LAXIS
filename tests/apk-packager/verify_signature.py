import hashlib
import io
import struct
import sys
import zipfile
from pathlib import Path
from cryptography import x509
from cryptography.hazmat.primitives import hashes, serialization
from cryptography.hazmat.primitives.asymmetric import padding
from cryptography.exceptions import InvalidSignature


def verify(apk):
    u32 = lambda b, p=0: struct.unpack_from('<I', b, p)[0]
    u64 = lambda b, p=0: struct.unpack_from('<Q', b, p)[0]
    def take(b):
        n = u32(b)
        assert n <= len(b) - 4
        return b[4:4+n], b[4+n:]
    eocd = apk.rfind(b'PK\x05\x06')
    cd = u32(apk, eocd + 16)
    assert apk[cd-16:cd] == b'APK Sig Block 42'
    size = u64(apk, cd-24)
    start = cd-size-8
    assert u64(apk, start) == size
    pairs = apk[start+8:cd-24]
    n = u64(pairs)
    assert n == len(pairs)-8 and u32(pairs,8) == 0x7109871a
    signers, rest = take(pairs[12:]); assert not rest
    signer, rest = take(signers); assert not rest
    signed, rest = take(signer)
    sigs, rest = take(rest)
    public, rest = take(rest); assert not rest
    sig, rest = take(sigs); assert not rest and u32(sig) == 0x103
    signature, rest = take(sig[4:]); assert not rest
    digests, rest = take(signed)
    certs, rest = take(rest)
    attrs, rest = take(rest); assert not attrs and not rest
    digest, rest = take(digests); assert not rest and u32(digest) == 0x103
    expected, rest = take(digest[4:]); assert not rest
    cert, rest = take(certs); assert not rest
    certificate = x509.load_der_x509_certificate(cert)
    pub = certificate.public_key()
    assert pub.public_bytes(serialization.Encoding.DER, serialization.PublicFormat.SubjectPublicKeyInfo) == public
    pub.verify(signature, signed, padding.PKCS1v15(), hashes.SHA256())
    fixed = bytearray(apk[eocd:]); struct.pack_into('<I',fixed,16,start)
    chunks = []
    for section in (apk[:start],apk[cd:eocd],fixed):
        for i in range(0,len(section),1048576):
            c = section[i:i+1048576]
            chunks.append(hashlib.sha256(b'\xa5'+struct.pack('<I',len(c))+c).digest())
    actual = hashlib.sha256(b'\x5a'+struct.pack('<I',len(chunks))+b''.join(chunks)).digest()
    if actual != expected:
        raise ValueError('content digest mismatch')
    with zipfile.ZipFile(io.BytesIO(apk)) as z:
        assert z.testzip() is None
        info=z.getinfo('resources.arsc'); p=info.header_offset
        fn, extra=struct.unpack_from('<HH',apk,p+26)
        assert (p+30+fn+extra)%4==0
    return len(chunks)

apk=Path(sys.argv[1]).read_bytes()
print(f'PASS: independent RSA/certificate and APK v2 digest verification ({verify(apk)} chunks), ZIP integrity and resource alignment')
changed=bytearray(apk);changed[100]^=1
try:
    verify(bytes(changed))
except (ValueError,InvalidSignature):
    print('PASS: modified signed content rejected')
else:
    raise AssertionError('tampered APK accepted')

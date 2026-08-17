import hashlib

from cryptography.hazmat.primitives import hashes, serialization
from cryptography.hazmat.primitives.asymmetric import ec, utils
from cryptography.exceptions import InvalidSignature


# Curve size (in bytes of one coordinate) -> matching SHA-2 digest, per FIPS 186.
_CURVE_HASH = {
    32: hashes.SHA256,   # secp256r1 / prime256v1
    48: hashes.SHA384,   # secp384r1
    66: hashes.SHA512,   # secp521r1
}


def sha384_hash(data: bytes) -> bytes:
    h = hashlib.sha384()
    h.update(data)
    return h.digest()


def der_to_raw_rs(der: bytes, curve_size: int) -> bytes:
    """Convert DER signature -> raw r||s (BIG-ENDIAN), fixed width per coordinate."""
    r, s = utils.decode_dss_signature(der)
    return r.to_bytes(curve_size, "big") + s.to_bytes(curve_size, "big")


def raw_to_der(rs_raw: bytes) -> bytes:
    """Convert raw r||s (BIG-ENDIAN) -> DER-encoded signature."""
    half = len(rs_raw) // 2
    r = int.from_bytes(rs_raw[:half], "big")
    s = int.from_bytes(rs_raw[half:], "big")
    return utils.encode_dss_signature(r, s)


def _curve_size_from_key(key) -> int:
    """Coordinate size in bytes for the key's EC curve (32, 48 or 66)."""
    size = (key.curve.key_size + 7) // 8
    if size not in _CURVE_HASH:
        raise ValueError("Unsupported EC curve: %s" % key.curve.name)
    return size


def _load_private_key(privkey_path: str):
    with open(privkey_path, "rb") as f:
        key = serialization.load_pem_private_key(f.read(), password=None)
    if not isinstance(key, ec.EllipticCurvePrivateKey):
        raise ValueError("Not an EC private key: %s" % privkey_path)
    return key


def _load_public_key(pubkey_path: str):
    with open(pubkey_path, "rb") as f:
        key = serialization.load_pem_public_key(f.read())
    if not isinstance(key, ec.EllipticCurvePublicKey):
        raise ValueError("Not an EC public key: %s" % pubkey_path)
    return key


def get_curve_size_priv(privkey_path: str) -> int:
    """Detect curve size from private key (32, 48 or 66 bytes)."""
    return _curve_size_from_key(_load_private_key(privkey_path))


def get_curve_size_pub(pubkey_path: str) -> int:
    """Detect curve size from public key (32, 48 or 66 bytes)."""
    return _curve_size_from_key(_load_public_key(pubkey_path))


class Crypto:

    @staticmethod
    def sign(data: bytes, privkey_path: str) -> bytes:
        """
        Sign data using ECDSA via the `cryptography` library.
        Returns raw r||s in BIG-ENDIAN (fixed width per coordinate).

        Unlike the previous OpenSSL-based implementation, no plaintext data,
        signature, or key material is ever written to a temporary file on disk.
        """
        key = _load_private_key(privkey_path)
        curve_size = _curve_size_from_key(key)
        hash_alg = _CURVE_HASH[curve_size]()

        der_sig = key.sign(data, ec.ECDSA(hash_alg))
        return der_to_raw_rs(der_sig, curve_size)

    @staticmethod
    def verify(data: bytes, raw_sig_be: bytes, pubkey_path: str) -> bool:
        """
        Verify a raw BIG-ENDIAN ECDSA signature using the `cryptography` library.
        Returns True if valid, False otherwise.
        """
        key = _load_public_key(pubkey_path)
        curve_size = _curve_size_from_key(key)
        hash_alg = _CURVE_HASH[curve_size]()

        der_sig = raw_to_der(raw_sig_be)
        try:
            key.verify(der_sig, data, ec.ECDSA(hash_alg))
            return True
        except InvalidSignature:
            return False

    # Backward-compatible aliases for existing callers.
    sign_with_openssl = sign
    verify_with_openssl = verify
